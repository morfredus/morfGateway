/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "morfgateway/HttpServer.h"
#include <morfbeacon/PortAllocator.h>
#include "morfgateway/OriginCheck.h"
#include "morfgateway/ModuleRegistry.h"
#include "morfgateway/DiscoveryModule.h"
#include "morfgateway/GatewayRules.h"
#include "morfgateway/SelfDescription.h"
#include "morfgateway/Version.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QHostAddress>
#include <QHostInfo>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDateTime>
#include <QUrl>
#include <QTimer>
#include <QtDebug>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QUrlQuery>

#include <utility>

namespace morfgateway {

namespace {
constexpr int kMaxRequestBytes = 65536;

QByteArray toJson(const QJsonObject& o) {
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

int contentLength(const QByteArray& headerBlock) {
    for (const QByteArray& line : headerBlock.split('\n')) {
        const QByteArray l = line.trimmed();
        if (l.toLower().startsWith("content-length:"))
            return l.mid(l.indexOf(':') + 1).trimmed().toInt();
    }
    return 0;
}
} // namespace

HttpServer::HttpServer(ServiceConfig config, ModuleRegistry* registry, DiscoveryModule* discovery,
                       QObject* parent)
    : QObject(parent),
      m_config(std::move(config)),
      m_registry(registry),
      m_discovery(discovery),
      m_server(new QTcpServer(this)),
      m_nam(new QNetworkAccessManager(this)) {
    connect(m_server, &QTcpServer::newConnection, this, &HttpServer::onNewConnection);
}

HttpServer::~HttpServer() = default;

bool HttpServer::start() {
    if (m_config.httpPort == 0)
        return false;
    m_uptime.start();
    QHostAddress addr(m_config.bindAddress);
    if (addr.isNull())
        addr = QHostAddress(QHostAddress::AnyIPv4);
    // Port prefere occupe : prendre le suivant, l'annonce morfBeacon porte le port reel.
    return morfbeacon::listenPreferred(*m_server, addr, m_config.httpPort);
}

void HttpServer::stop()            { m_server->close(); }
bool HttpServer::isListening() const { return m_server->isListening(); }
quint16 HttpServer::port() const   { return m_server->isListening() ? m_server->serverPort() : 0; }

void HttpServer::onNewConnection() {
    while (m_server->hasPendingConnections()) {
        QTcpSocket* sock = m_server->nextPendingConnection();
        connect(sock, &QTcpSocket::readyRead, this, [this, sock]() { onSocketReadyRead(sock); });
        connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
    }
}

void HttpServer::onSocketReadyRead(QTcpSocket* sock) {
    QByteArray buf = sock->property("buf").toByteArray();
    buf += sock->readAll();

    const int headerEnd = buf.indexOf("\r\n\r\n");
    if (headerEnd < 0) {
        if (buf.size() > kMaxRequestBytes) { sock->abort(); return; }
        sock->setProperty("buf", buf);
        return;
    }

    const QByteArray headerBlock = buf.left(headerEnd);
    const int needed = contentLength(headerBlock);
    const int bodyStart = headerEnd + 4;
    if (buf.size() - bodyStart < needed) {
        if (buf.size() > kMaxRequestBytes) { sock->abort(); return; }
        sock->setProperty("buf", buf);
        return;
    }

    const int lineEnd = buf.indexOf("\r\n");
    const QList<QByteArray> parts = buf.left(lineEnd).split(' ');
    const QByteArray method = parts.value(0);
    const QByteArray path   = parts.value(1);

    // Garde CSRF : une ecriture venue d'une autre origine web est refusee avant tout routage.
    sock->setProperty("cors", allowsCors(method));
    if (isCrossOriginWrite(method, headerBlock)) {
        sock->setProperty("buf", QByteArray());
        reply(sock, 403, "Forbidden", "{\"error\":\"cross_origin_forbidden\"}");
        return;
    }

    sock->setProperty("buf", QByteArray());
    handleRequest(sock, method, path, headerBlock);
}

void HttpServer::handleRequest(QTcpSocket* sock, const QByteArray& method,
                               const QByteArray& rawTarget, const QByteArray& headerBlock) {
    const int q = rawTarget.indexOf('?');
    const QByteArray path  = rawTarget.left(q < 0 ? rawTarget.size() : q);
    const QByteArray query = q < 0 ? QByteArray() : rawTarget.mid(q + 1);

    // Lecture seule : la passerelle ne relaie jamais une ecriture (observer, pas controler).
    if (method != "GET") {
        replyError(sock, 405, "Method Not Allowed", "method_not_allowed", QStringLiteral("GET uniquement"));
        return;
    }
    if (path == "/healthz") { reply(sock, 200, "OK", "{\"status\":\"ok\"}"); return; }
    if (path == "/status")  { reply(sock, 200, "OK", buildStatusJson()); return; }

    static const QByteArray kServices = "/api/v1/services";
    static const QByteArray kCaps     = "/api/v1/capabilities/";
    static const QByteArray kRelay    = "/relay/";

    if (path == kServices) {
        const QString cap = QUrlQuery(QString::fromLatin1(query)).queryItemValue(QStringLiteral("capability"));
        QJsonObject o;
        o["services"] = m_discovery->servicesJson(cap);
        o["ts"]       = static_cast<double>(QDateTime::currentSecsSinceEpoch());
        reply(sock, 200, "OK", toJson(o));
        return;
    }
    if (path.startsWith(kServices + "/")) {
        const QByteArray rest = path.mid(kServices.size() + 1);
        const int r = rest.indexOf(kRelay);
        const QString instance = QUrl::fromPercentEncoding(r < 0 ? rest : rest.left(r));
        if (r < 0) {                                       // fiche du service (meme hors ligne)
            for (const QJsonValue& v : m_discovery->servicesJson())
                if (v.toObject().value("instance").toString() == instance) {
                    reply(sock, 200, "OK", toJson(v.toObject()));
                    return;
                }
            replyError(sock, 404, "Not Found", "service_not_found");
            return;
        }
        SeenService svc;
        if (!m_discovery->find(instance, &svc)) {
            replyError(sock, 404, "Not Found", "service_not_found", instance);
            return;
        }
        relay(sock, svc, rest.mid(r + kRelay.size()), query, headerBlock);
        return;
    }
    if (path.startsWith(kCaps)) {
        const QByteArray rest = path.mid(kCaps.size());
        const int r = rest.indexOf(kRelay);
        if (r < 0) { replyError(sock, 404, "Not Found", "not_found"); return; }
        const QString cap = QUrl::fromPercentEncoding(rest.left(r));
        SeenService svc;
        if (!m_discovery->provider(cap, &svc)) {
            replyError(sock, 404, "Not Found", "no_provider", cap);
            return;
        }
        relay(sock, svc, rest.mid(r + kRelay.size()), query, headerBlock);
        return;
    }
    replyError(sock, 404, "Not Found", "not_found");
}

// Relais d'un GET vers un service decouvert. La cible n'est JAMAIS fournie par le client :
// c'est l'adresse d'ou l'annonce est venue (garde LAN dans DiscoveryModule) + le port annonce.
void HttpServer::relay(QTcpSocket* sock, const SeenService& svc, const QByteArray& restRaw,
                       const QByteArray& query, const QByteArray& headerBlock) {
    sock->setProperty("cors", false);       // donnees d'un autre service : pas d'ACAO:* pour les pages web
    if (!isRelayablePath(QUrl::fromPercentEncoding(restRaw))) {
        replyError(sock, 400, "Bad Request", "path_not_relayable", QStringLiteral("status, healthz ou api/..."));
        return;
    }
    QByteArray target = "http://" + svc.address.toLatin1() + ':' + QByteArray::number(svc.statusPort)
                      + '/' + restRaw;
    if (!query.isEmpty())
        target += '?' + query;
    const QUrl url = QUrl::fromEncoded(target, QUrl::StrictMode);
    if (!url.isValid()) {
        replyError(sock, 400, "Bad Request", "bad_url");
        return;
    }

    QNetworkRequest req(url);
    req.setTransferTimeout(m_config.relayTimeoutMs);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    // Seuls trois en-tetes du client traversent : la cle morfPhoto (Bearer), la
    // revalidation ETag et le format demande. Rien d'autre.
    for (const char* h : {"authorization", "if-none-match", "accept"}) {
        const QByteArray v = headerValue(headerBlock, h);
        if (!v.isEmpty())
            req.setRawHeader(h, v);
    }

    QNetworkReply* rep = m_nam->get(req);
    QPointer<QTcpSocket> client(sock);
    const int maxBytes = m_config.relayMaxBytes;
    connect(rep, &QNetworkReply::downloadProgress, rep, [rep, maxBytes](qint64 got, qint64) {
        if (got > maxBytes) {
            rep->setProperty("too_large", true);
            rep->abort();
        }
    });
    connect(rep, &QNetworkReply::finished, this, [this, rep, client, svc]() {
        rep->deleteLater();
        if (!client)
            return;                                   // le client est parti
        const int status = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (rep->property("too_large").toBool()) {
            replyError(client, 502, "Bad Gateway", "upstream_too_large", svc.instance);
        } else if (status > 0) {
            // Reponse HTTP recue (meme 4xx/5xx) : relayee telle quelle, code compris.
            QByteArray extra;
            const QByteArray etag = rep->rawHeader("ETag");
            if (!etag.isEmpty())
                extra += "ETag: " + etag + "\r\n";
            QByteArray ct = rep->header(QNetworkRequest::ContentTypeHeader).toByteArray();
            if (ct.isEmpty())
                ct = "application/octet-stream";
            QByteArray reason = rep->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toByteArray();
            reply(client, status, reason.isEmpty() ? QByteArray("Relayed") : reason, rep->readAll(), ct, extra);
        } else if (rep->error() == QNetworkReply::TimeoutError) {
            replyError(client, 504, "Gateway Timeout", "upstream_timeout", svc.instance);
        } else {
            qWarning().noquote() << "Relais en echec vers" << svc.instance << ":" << rep->errorString();
            replyError(client, 502, "Bad Gateway", "upstream_unreachable", rep->errorString());
        }
    });
}

void HttpServer::replyError(QTcpSocket* sock, int code, const QByteArray& reason,
                            const QByteArray& error, const QString& detail) {
    QJsonObject o;
    o["error"] = QString::fromLatin1(error);
    if (!detail.isEmpty())
        o["detail"] = detail;
    reply(sock, code, reason, toJson(o));
}

QByteArray HttpServer::buildStatusJson() const {
    QJsonObject o;
    o["app"]      = m_config.appName;
    o["host"]     = QHostInfo::localHostName();
    o["version"]  = morfgateway::version();
    o["proto"]    = QString::fromLatin1(morfgateway::kProtocol);
    o["state"]    = m_registry ? m_registry->state() : QStringLiteral("ok");
    o["uptime_s"] = static_cast<double>(m_uptime.isValid() ? m_uptime.elapsed() / 1000 : 0);
    o["ts"]       = static_cast<double>(QDateTime::currentSecsSinceEpoch());
    o["metrics"]  = m_registry ? m_registry->metrics() : QJsonObject{};

    // Activite EN COURS (contrat generique `activity/1`) : champ OPTIONNEL, present
    // seulement quand un module travaille, lu en temps reel par morfMonitor. Jamais
    // dans le heartbeat beacon. Voir morfSystem/docs/CONTRAT-ACTIVITE.md.
    const QJsonObject activity = m_registry ? m_registry->activity() : QJsonObject{};
    if (!activity.isEmpty())
        o["activity"] = activity;

    // Detail annonce (API) depuis le point UNIQUE. MODELE : tout service
    // morfSystem se decrit ainsi. describeService n'emet `web_ui` que si une
    // interface est declaree dans fillAnnouncedDetail ; ce service etant
    // sans interface, seul le bloc `api` apparait.
    morfbeacon::PresenceConfig self;
    fillAnnouncedDetail(self);
    const QJsonObject detail = morfbeacon::describeService(self, port());
    for (auto it = detail.constBegin(); it != detail.constEnd(); ++it)
        o[it.key()] = it.value();

    return toJson(o);
}

void HttpServer::reply(QTcpSocket* sock, int code, const QByteArray& reason, const QByteArray& body,
                       const QByteArray& contentType, const QByteArray& extraHeaders) {
    QByteArray resp;
    resp += "HTTP/1.1 " + QByteArray::number(code) + " " + reason + "\r\n";
    resp += "Content-Type: " + contentType + "\r\n" + extraHeaders;
    resp += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    // Jamais d'ACAO sur une ecriture (garde CSRF) ; conserve sur GET/HEAD pour les clients web.
    if (sock->property("cors").toBool())
        resp += "Access-Control-Allow-Origin: *\r\n";
    resp += "Connection: close\r\n\r\n";
    resp += body;
    sock->write(resp);
    sock->flush();
    // Fermeture ASYNCHRONE, jamais bloquante. disconnectFromHost() passe la socket en
    // ClosingState et Qt draine le tampon restant EN ARRIERE-PLAN avant de fermer
    // (disconnected -> deleteLater). Une boucle waitForBytesWritten bloquerait le THREAD
    // PRINCIPAL le temps qu'un client lent absorbe la reponse, et gelerait au passage le
    // heartbeat morfBeacon (meme event-loop).
    sock->disconnectFromHost();
    // Garde-fou : un client reellement mort laisserait la socket en ClosingState. Coupure
    // apres 10 s ; `sock` sert d'objet-contexte, donc le timer est annule si la socket est
    // deja detruite (aucun pointeur pendouillant).
    QTimer::singleShot(10000, sock, [sock]() {
        if (sock->state() != QAbstractSocket::UnconnectedState)
            sock->abort();
    });
}

} // namespace morfgateway

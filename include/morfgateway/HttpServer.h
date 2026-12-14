/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QByteArray>
#include "morfgateway/ServiceConfig.h"

class QTcpServer;
class QTcpSocket;
class QNetworkAccessManager;

namespace morfgateway {

class ModuleRegistry;
class DiscoveryModule;
struct SeenService;

// -----------------------------------------------------------------------------
// HttpServer : serveur HTTP/1.1 minimal de la passerelle. LECTURE SEULE : toute
// methode autre que GET est refusee (405). Contrat complet : docs/fr/API.md.
//
//   GET /status, /healthz
//   GET /api/v1/services[?capability=x]               services vus sur le LAN
//   GET /api/v1/services/{instance}                    un service
//   GET /api/v1/services/{instance}/relay/{chemin}     relais vers ce service
//   GET /api/v1/capabilities/{capacite}/relay/{chemin} relais vers le premier
//                                                      fournisseur en ligne
// -----------------------------------------------------------------------------
class HttpServer : public QObject {
    Q_OBJECT
public:
    HttpServer(ServiceConfig config, ModuleRegistry* registry, DiscoveryModule* discovery,
               QObject* parent = nullptr);
    ~HttpServer() override;

    bool start();
    void stop();
    bool isListening() const;
    quint16 port() const;

private:
    void onNewConnection();
    void onSocketReadyRead(QTcpSocket* sock);
    void handleRequest(QTcpSocket* sock, const QByteArray& method, const QByteArray& rawTarget,
                       const QByteArray& headerBlock);
    void relay(QTcpSocket* sock, const SeenService& svc, const QByteArray& restRaw,
               const QByteArray& query, const QByteArray& headerBlock);
    QByteArray buildStatusJson() const;
    void reply(QTcpSocket* sock, int code, const QByteArray& reason, const QByteArray& body,
               const QByteArray& contentType = "application/json; charset=utf-8",
               const QByteArray& extraHeaders = QByteArray());
    void replyError(QTcpSocket* sock, int code, const QByteArray& reason,
                    const QByteArray& error, const QString& detail = QString());

    ServiceConfig          m_config;
    ModuleRegistry*        m_registry;
    DiscoveryModule*       m_discovery;
    QTcpServer*            m_server;
    QNetworkAccessManager* m_nam;
    QElapsedTimer          m_uptime;
};

} // namespace morfgateway

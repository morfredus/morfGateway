/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "morfgateway/DiscoveryModule.h"
#include "morfgateway/GatewayRules.h"

#include <QDateTime>
#include <QJsonArray>
#include <QUdpSocket>
#include <QNetworkDatagram>
#include <QtDebug>
#include <algorithm>

namespace morfgateway {

DiscoveryModule::DiscoveryModule(quint16 udpPort, int ttlS, QObject* parent)
    : IModule(QStringLiteral("discovery"), QStringLiteral("discovery"), parent),
      m_udpPort(udpPort), m_ttlS(ttlS), m_socket(new QUdpSocket(this)) {
    connect(m_socket, &QUdpSocket::readyRead, this, &DiscoveryModule::onDatagram);
}

bool DiscoveryModule::start() {
    // ShareAddress : morfMonitor ou un autre service du parc peut ecouter le meme
    // port sur cette machine, chacun recoit les annonces.
    m_listening = m_socket->bind(QHostAddress::AnyIPv4, m_udpPort,
                                 QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    if (!m_listening)
        qWarning().noquote() << "Decouverte inactive : ecoute UDP" << m_udpPort
                             << "impossible :" << m_socket->errorString();
    return m_listening;
}

void DiscoveryModule::stop() {
    m_socket->close();
    m_listening = false;
}

void DiscoveryModule::onDatagram() {
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram d = m_socket->receiveDatagram();
        const QJsonObject o = parseBeacon(d.data());
        if (o.isEmpty() || !isLanAddress(d.senderAddress()))
            continue;                                   // bruit, ou expediteur hors LAN : ignore
        SeenService s;
        s.instance   = o.value("instance").toString();
        s.app        = o.value("app").toString();
        s.host       = o.value("host").toString();
        s.version    = o.value("version").toString();
        s.state      = o.value("state").toString();
        s.role       = o.value("role").toString(QStringLiteral("host"));
        s.statusPort = static_cast<quint16>(o.value("status_port").toInt());
        s.address    = QHostAddress(d.senderAddress().toIPv4Address()).toString();
        for (const QJsonValue& c : o.value("capabilities").toArray())
            s.capabilities << c.toString();
        s.lastSeenMs = QDateTime::currentMSecsSinceEpoch();
        const bool fresh = !m_seen.contains(s.instance);
        m_seen.insert(s.instance, s);
        if (fresh) {
            qInfo().noquote() << "Service decouvert :" << s.instance << s.address << s.capabilities;
            emit updated(id());
        }
    }
}

bool DiscoveryModule::online(const SeenService& s) const {
    return QDateTime::currentMSecsSinceEpoch() - s.lastSeenMs <= qint64(m_ttlS) * 1000;
}

QJsonObject DiscoveryModule::toJson(const SeenService& s) const {
    QJsonObject o;
    o["instance"]     = s.instance;
    o["app"]          = s.app;
    o["host"]         = s.host;
    o["version"]      = s.version;
    o["state"]        = s.state;
    o["role"]         = s.role;
    o["address"]      = s.address;
    o["status_port"]  = s.statusPort;
    o["capabilities"] = QJsonArray::fromStringList(s.capabilities);
    o["online"]       = online(s);
    o["age_s"]        = static_cast<double>((QDateTime::currentMSecsSinceEpoch() - s.lastSeenMs) / 1000);
    return o;
}

QJsonArray DiscoveryModule::servicesJson(const QString& capability) const {
    QList<SeenService> all = m_seen.values();
    std::sort(all.begin(), all.end(), [](const SeenService& a, const SeenService& b) { return a.instance < b.instance; });
    QJsonArray arr;
    for (const SeenService& s : all)
        if (capability.isEmpty() || s.capabilities.contains(capability))
            arr.append(toJson(s));
    return arr;
}

bool DiscoveryModule::find(const QString& instance, SeenService* out) const {
    const auto it = m_seen.constFind(instance);
    if (it == m_seen.constEnd() || !online(*it))
        return false;
    *out = *it;
    return true;
}

bool DiscoveryModule::provider(const QString& capability, SeenService* out) const {
    QStringList keys = m_seen.keys();
    std::sort(keys.begin(), keys.end());
    for (const QString& k : keys) {
        const SeenService& s = m_seen[k];
        if (online(s) && s.capabilities.contains(capability)) { *out = s; return true; }
    }
    return false;
}

QJsonObject DiscoveryModule::statusJson() const {
    int on = 0;
    for (const SeenService& s : m_seen) on += online(s);
    QJsonObject o;
    o["listening"]       = m_listening;
    o["services_known"]  = m_seen.size();
    o["services_online"] = on;
    return o;
}

} // namespace morfgateway

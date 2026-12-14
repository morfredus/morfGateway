/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QHash>
#include <QJsonObject>
#include <QStringList>
#include "morfgateway/IModule.h"

class QUdpSocket;

namespace morfgateway {

// Un service vu passer sur le LAN (derniere annonce recue).
struct SeenService {
    QString     instance, app, host, version, state, role, address;
    QStringList capabilities;
    quint16     statusPort = 0;
    qint64      lastSeenMs = 0;      // QDateTime::currentMSecsSinceEpoch()
};

// -----------------------------------------------------------------------------
// DiscoveryModule : ecoute les annonces morfBeacon (45454/UDP) et tient la table
// des services du parc. OBSERVE seulement : n'emet rien, ne modifie rien.
// Un service est retrouve par sa CAPACITE (providers), jamais par son nom.
// -----------------------------------------------------------------------------
class DiscoveryModule : public IModule {
    Q_OBJECT
public:
    DiscoveryModule(quint16 udpPort, int ttlS, QObject* parent = nullptr);

    bool start() override;
    void stop() override;
    QJsonObject statusJson() const override;

    // Vue JSON d'un service ; `online` = annonce plus recente que le TTL.
    QJsonObject toJson(const SeenService& s) const;
    QJsonArray  servicesJson(const QString& capability = QString()) const;
    bool        find(const QString& instance, SeenService* out) const;
    // Premier fournisseur EN LIGNE d'une capacite (ordre d'instance : deterministe).
    bool        provider(const QString& capability, SeenService* out) const;

private:
    bool online(const SeenService& s) const;
    void onDatagram();

    quint16     m_udpPort;
    int         m_ttlS;
    QUdpSocket* m_socket;
    bool        m_listening = false;
    QHash<QString, SeenService> m_seen;      // cle = instance
};

} // namespace morfgateway

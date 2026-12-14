/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QString>
#include <QJsonObject>
#include <QtGlobal>

namespace morfgateway {

// -----------------------------------------------------------------------------
// ServiceConfig : configuration complete du service, chargee depuis un fichier
// JSON (voir config/morfgateway.example.json). Aucune valeur metier : la
// passerelle ne connait que le parc (annonces beacon) et le relais HTTP.
// -----------------------------------------------------------------------------
struct ServiceConfig {
    QString appName    = QStringLiteral("morfGateway");
    QString instanceId;                              // defaut = appName@hostname

    // Port HTTP reserve dans 'ports.allocations' de morfTools/ecosystem.json.
    // Defaut COMPILE : il s'applique quand aucun fichier de configuration n'est trouve.
    quint16 httpPort    = 8795;                      // 0 => pas de serveur HTTP
    QString bindAddress = QStringLiteral("0.0.0.0");

    // Annonce de presence sur le LAN via morfBeacon.
    bool    beaconEnabled    = true;
    quint16 beaconUdpPort    = 45454;                // port du parc morfSystem
    int     beaconIntervalMs = 15000;

    // Decouverte : un service sans annonce depuis ttl_s secondes est « hors ligne »
    // (4 battements manques a la cadence par defaut de 15 s).
    int discoveryTtlS = 60;

    // Relais : delai total d'une requete vers un service, et taille maximale de la
    // reponse relayee (tout est tenu en memoire : la carte du Pi n'a que 1 Go).
    int relayTimeoutMs = 30000;
    int relayMaxBytes  = 64 * 1024 * 1024;

    static ServiceConfig fromJson(const QJsonObject& root) {
        ServiceConfig c;
        if (root.contains("app_name"))     c.appName     = root.value("app_name").toString(c.appName);
        if (root.contains("instance_id"))  c.instanceId  = root.value("instance_id").toString();
        if (root.contains("http_port"))    c.httpPort    = static_cast<quint16>(root.value("http_port").toInt(c.httpPort));
        if (root.contains("bind_address")) c.bindAddress = root.value("bind_address").toString(c.bindAddress);

        const QJsonObject beacon = root.value("beacon").toObject();
        if (beacon.contains("enabled"))     c.beaconEnabled    = beacon.value("enabled").toBool(c.beaconEnabled);
        if (beacon.contains("udp_port"))    c.beaconUdpPort    = static_cast<quint16>(beacon.value("udp_port").toInt(c.beaconUdpPort));
        if (beacon.contains("interval_ms")) c.beaconIntervalMs = beacon.value("interval_ms").toInt(c.beaconIntervalMs);

        const QJsonObject discovery = root.value("discovery").toObject();
        if (discovery.contains("ttl_s")) c.discoveryTtlS = qMax(5, discovery.value("ttl_s").toInt(c.discoveryTtlS));

        const QJsonObject relay = root.value("relay").toObject();
        if (relay.contains("timeout_ms")) c.relayTimeoutMs = qMax(1000, relay.value("timeout_ms").toInt(c.relayTimeoutMs));
        if (relay.contains("max_bytes"))  c.relayMaxBytes  = qMax(1024, relay.value("max_bytes").toInt(c.relayMaxBytes));
        return c;
    }
};

} // namespace morfgateway

/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QByteArray>
#include <QHostAddress>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace morfgateway {

// -----------------------------------------------------------------------------
// Regles pures de la passerelle (en-tete seul, sans reseau) : testables sans
// demarrer le service. Ce sont les deux gardes de securite du relais.
// -----------------------------------------------------------------------------

// Garde 1 - on ne relaie QUE vers une machine du reseau local. Une annonce dont
// l'expediteur est une adresse publique est ignoree : la passerelle ne devient
// jamais un relais vers Internet (principe « le LAN est nominal »).
inline bool isLanAddress(const QHostAddress& a) {
    if (a.isLoopback())
        return true;
    static const QList<QPair<QHostAddress, int>> nets = {
        {QHostAddress(QStringLiteral("10.0.0.0")), 8},
        {QHostAddress(QStringLiteral("172.16.0.0")), 12},
        {QHostAddress(QStringLiteral("192.168.0.0")), 16},
        {QHostAddress(QStringLiteral("169.254.0.0")), 16},
        {QHostAddress(QStringLiteral("100.64.0.0")), 10},   // Tailscale / CGNAT
    };
    bool ok = false;
    const QHostAddress v4(a.toIPv4Address(&ok));             // gere aussi ::ffff:a.b.c.d
    if (!ok)
        return false;
    for (const auto& n : nets)
        if (v4.isInSubnet(n.first, n.second))
            return true;
    return false;
}

// Garde 2 - chemin relayable. `decoded` est le chemin APRES decodage pourcent, sans
// le « / » initial (ex. « api/v1/photos »). Seuls /status, /healthz et /api/... sont
// relayes ; tout ce qui sort de cet espace (« .. », « // », antislash, caracteres de
// controle, « ? » ou « # » deguises) est refuse.
inline bool isRelayablePath(const QString& decoded) {
    if (decoded.isEmpty())
        return false;
    for (const QChar c : decoded)
        if (c.unicode() < 0x20 || c == QLatin1Char('\\') || c == QLatin1Char('?') || c == QLatin1Char('#'))
            return false;
    if (decoded.contains(QLatin1String("..")) || decoded.contains(QLatin1String("//")))
        return false;
    return decoded == QLatin1String("status") || decoded == QLatin1String("healthz")
        || decoded.startsWith(QLatin1String("api/"));
}

// Lit un datagramme morfBeacon. Renvoie un objet vide s'il n'est pas un battement
// valide (JSON, proto « morfbeacon/N », instance et port d'etat presents).
inline QJsonObject parseBeacon(const QByteArray& datagram) {
    const QJsonObject o = QJsonDocument::fromJson(datagram).object();
    const int port = o.value("status_port").toInt();
    if (!o.value("proto").toString().startsWith(QLatin1String("morfbeacon/"))
        || o.value("instance").toString().isEmpty() || port < 1 || port > 65535)
        return {};
    return o;
}

} // namespace morfgateway

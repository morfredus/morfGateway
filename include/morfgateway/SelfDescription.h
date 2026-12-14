/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include "morfbeacon/PresenceConfig.h"

namespace morfgateway {

// -----------------------------------------------------------------------------
// fillAnnouncedDetail : renseigne le DETAIL annonce du service dans un
// PresenceConfig, pour que morfbeacon::describeService le serialise dans /status.
//
// Detail annonce de morfGateway (API) pour le parc. Un service morfSystem se rend « bavard » d'une seule facon :
// >>>   1. lister ici son API (methode, chemin, resume) ;
// >>>   2. si -- et seulement si -- il expose une interface web, renseigner
// >>>      pc.webUiPath / pc.webUiLabel / pc.webUiDescription (voir morfAnalytics
// >>>      et morfMonitor). Sans interface, ne rien mettre : describeService
// >>>      n'emettra alors que le bloc `api`, sans cle `web_ui` fantome.
// >>>   3. appeler describeService dans HttpServer::buildStatusJson (fait plus bas).
//
// Point UNIQUE : le detail annonce est defini une seule fois, ici. Le heartbeat
// morfBeacon, lui, reste maigre -- il annonce des CAPACITES, pas l'API -- donc
// Service.cpp n'appelle pas cette fonction : le detail ne vit que dans /status.
//
// En-tete (inline) : aucun fichier source ni entree CMake supplementaires.
inline void fillAnnouncedDetail(morfbeacon::PresenceConfig& pc) {
    pc.api = {
        {QStringLiteral("GET"), QStringLiteral("/api/v1/services"),
         QStringLiteral("services vus sur le LAN ; filtre ?capability=")},
        {QStringLiteral("GET"), QStringLiteral("/api/v1/services/{instance}"),
         QStringLiteral("fiche d'un service (annonce beacon)")},
        {QStringLiteral("GET"), QStringLiteral("/api/v1/services/{instance}/relay/{chemin}"),
         QStringLiteral("relais GET en lecture seule vers un service (status, healthz, api/...)")},
        {QStringLiteral("GET"), QStringLiteral("/api/v1/capabilities/{capacite}/relay/{chemin}"),
         QStringLiteral("relais GET vers le premier fournisseur en ligne d'une capacite")},
    };
}

} // namespace morfgateway

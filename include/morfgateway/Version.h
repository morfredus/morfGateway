/*
 * morfGateway
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QString>

namespace morfgateway {

// Version, injectee par CMake depuis le fichier VERSION.
#ifndef MORFGATEWAY_VERSION
#  define MORFGATEWAY_VERSION "dev"
#endif

inline QString version() { return QStringLiteral(MORFGATEWAY_VERSION); }

// Version du protocole HTTP/JSON expose. >>> A ADAPTER si l'API change. <<<
inline constexpr const char* kProtocol = "morfgateway/1";

} // namespace morfgateway

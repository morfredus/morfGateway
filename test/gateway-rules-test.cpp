/*
 * morfGateway - test des regles pures (garde LAN, chemins relayables, annonces)
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "morfgateway/GatewayRules.h"

#include <cstdio>
#include <cstdlib>

#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "ECHEC ligne %d : %s\n", __LINE__, #cond); \
                                        std::exit(1); } } while (0)

using namespace morfgateway;

int main() {
    // Garde LAN
    CHECK(isLanAddress(QHostAddress("192.168.1.20")));
    CHECK(isLanAddress(QHostAddress("10.1.2.3")));
    CHECK(isLanAddress(QHostAddress("172.20.0.1")));
    CHECK(isLanAddress(QHostAddress("127.0.0.1")));
    CHECK(isLanAddress(QHostAddress("::ffff:192.168.1.5")));
    CHECK(!isLanAddress(QHostAddress("8.8.8.8")));
    CHECK(!isLanAddress(QHostAddress("172.32.0.1")));
    CHECK(!isLanAddress(QHostAddress("2001:db8::1")));

    // Chemins relayables
    CHECK(isRelayablePath("status"));
    CHECK(isRelayablePath("healthz"));
    CHECK(isRelayablePath("api/v1/photos/summary"));
    CHECK(!isRelayablePath(""));
    CHECK(!isRelayablePath("etc/passwd"));
    CHECK(!isRelayablePath("api/../etc/passwd"));
    CHECK(!isRelayablePath("api//x"));
    CHECK(!isRelayablePath("api/x\\y"));
    CHECK(!isRelayablePath("api/x?y=1"));
    CHECK(!isRelayablePath(QString("api/x\r\nHost: evil")));
    CHECK(!isRelayablePath("apix"));

    // Annonces
    const QByteArray ok = R"({"proto":"morfbeacon/1","instance":"morfPhoto@pi","status_port":8793,"capabilities":["photo_index"]})";
    CHECK(!parseBeacon(ok).isEmpty());
    CHECK(parseBeacon("pas du json").isEmpty());
    CHECK(parseBeacon(R"({"proto":"autre/1","instance":"x","status_port":80})").isEmpty());
    CHECK(parseBeacon(R"({"proto":"morfbeacon/1","instance":"x","status_port":0})").isEmpty());
    CHECK(parseBeacon(R"({"proto":"morfbeacon/1","status_port":80})").isEmpty());

    std::puts("gateway-rules : OK");
    return 0;
}

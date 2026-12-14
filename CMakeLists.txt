cmake_minimum_required(VERSION 3.21)

# =============================================================================
#  morfGateway - service morfSystem (decouverte du parc + relais HTTP en lecture seule).
#
#  Le seul module est DiscoveryModule (voir IModule) ; tenir la liste de sources
#  ci-dessous a jour.
# =============================================================================

# Version pilotee par le fichier VERSION (convention morfSystem).
set(MORFGATEWAY_VERSION_FILE "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MORFGATEWAY_VERSION_FILE}")
file(STRINGS "${MORFGATEWAY_VERSION_FILE}" MORFGATEWAY_VERSION_FROM_FILE LIMIT_COUNT 1)
string(STRIP "${MORFGATEWAY_VERSION_FROM_FILE}" MORFGATEWAY_VERSION_FROM_FILE)

project(morfGateway VERSION "${MORFGATEWAY_VERSION_FROM_FILE}" LANGUAGES CXX)

# --- Standard C++ ---------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Qt : generation automatique du moc (classes QObject) -----------------
set(CMAKE_AUTOMOC ON)

# Core + Network : serveur HTTP entrant, client HTTP sortant, JSON. Ajouter
# ici les modules Qt dont le METIER a besoin (SerialPort, Sql, ...).
find_package(Qt6 REQUIRED COMPONENTS Core Network)

# --- Enregistrement des compilations (best-effort) ------------------------
# Chronometre le vrai travail des compilateurs et signale la duree a
# morfAnalytics (POST /api/monitor/activity), QUEL QUE SOIT le declencheur :
# `cmake --build` direct, `morf upgrade` ou un deploiement morfDeploy (un
# marqueur evite le double comptage cote morfDeploy). Sans URL configuree
# (machine hors parc), c'est un no-op silencieux. A appeler AVANT les cibles.
include("${CMAKE_CURRENT_SOURCE_DIR}/third_party/morf/morfdeploy/record_compile.cmake")
morf_enable_compile_recording()

# --- Dependance morfBeacon (annonce de presence sur le LAN) ---------------
# morfBeacon est EMBARQUE (copie vendoree) dans third_party/morf/beacon, lie
# statiquement : le projet se compile sans dependre d'aucun depot externe, a
# l'identique sous Windows, Linux x64 et Raspberry Pi (ARM64).
# Ne pas editer third_party/ ; resynchroniser avec scripts/sync-morf.(sh|ps1).
if(NOT TARGET morfBeacon::morfBeacon)
    add_subdirectory(third_party/morf/beacon)
endif()

# --- Bibliotheque ---------------------------------------------------------
add_library(morfGateway STATIC
    src/ModuleRegistry.cpp
    src/HttpServer.cpp
    src/Service.cpp
    src/Paths.cpp                         # resolution des emplacements (doctrine FILESYSTEM.md)
    src/DiscoveryModule.cpp
    include/morfgateway/IModule.h
    include/morfgateway/ModuleRegistry.h
    include/morfgateway/ServiceConfig.h
    include/morfgateway/DiscoveryModule.h
    include/morfgateway/GatewayRules.h
    include/morfgateway/HttpServer.h
    include/morfgateway/Service.h
    include/morfgateway/Version.h
)
add_library(morfGateway::morfGateway ALIAS morfGateway)

target_include_directories(morfGateway PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(morfGateway
    PUBLIC  Qt6::Core Qt6::Network
    PRIVATE morfBeacon::morfBeacon)

# Numero de version accessible depuis le code.
target_compile_definitions(morfGateway PUBLIC MORFGATEWAY_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(morfGateway PRIVATE /utf-8)
endif()

# --- Cible service (le demon autonome) ------------------------------------
add_subdirectory(service)

# Signale la duree de compile a morfAnalytics apres le lien du binaire de service.
morf_record_target_build(morfgateway "morfGateway")

# --- Test des regles de la passerelle (garde LAN, chemins relayables, annonces) et
#     du controle d'origine (garde CSRF) : sans reseau.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    foreach(t origin-check gateway-rules)
        string(REPLACE "-" "_" tname "morfgateway_${t}_test")
        add_executable(${tname} test/${t}-test.cpp)
        target_include_directories(${tname} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(${tname} PRIVATE Qt6::Core Qt6::Network)
        add_test(NAME ${t} COMMAND ${tname})
    endforeach()
endif()

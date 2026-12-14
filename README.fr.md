# morfGateway

*Lire dans une autre langue : [English](README.md) · **Français** (ce document).*

[![Version](https://img.shields.io/badge/version-0.1.0-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only-blue)

**morfGateway relaie, en lecture seule, les données des services du parc morfSystem qu'il découvre par capacité.**

Un client (Sillage Desktop par exemple) lui demande « donne-moi le fournisseur de `photo_library` » au lieu
de connaître l'adresse de morfPhoto. La passerelle écoute les annonces morfBeacon, tient la liste des
services vus sur le LAN et relaie les `GET`. Aucune logique métier, aucune copie des données, aucune
dépendance obligatoire : sans elle, ses clients continuent avec leurs sources locales.

Contrat complet : [docs/fr/API.md](docs/fr/API.md).

## Compiler

Nécessite **Qt 6** (Core, Network). morfBeacon est vendoré dans `third_party/morf/beacon`.

```sh
cmake --preset mingw        # ou linux / linux-arm64
cmake --build --preset mingw
ctest --test-dir build-mingw
```

## Lancer

```sh
./build-mingw/service/morfgateway.exe
curl http://127.0.0.1:8795/api/v1/services
curl http://127.0.0.1:8795/api/v1/capabilities/photo_library/relay/api/v1/photos/summary
```

Port HTTP : 8795 (registre `ports.allocations` de `morfTools/ecosystem.json`).

## Installer en service

```sh
sudo ./service.py install      # compile si besoin, installe, démarre
sudo ./service.py update       # recompile, remplace le binaire, redémarre
sudo ./service.py uninstall    # désinscrit, en conservant la configuration
./service.py status
```

Le service est déclaré dans `service.json` (nom, dossiers, configuration).

## Documentation

- [Contrat HTTP](docs/fr/API.md) - routes, relais, erreurs.
- [Architecture](docs/fr/ARCHITECTURE.md) - les classes et le fil d'exécution.
- [Emplacements des fichiers](docs/fr/FILESYSTEM.md) - config, état, programme.

## Licence

GPL-3.0-only - © 2026 morfredus.

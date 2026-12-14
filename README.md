# morfGateway

*Read in another language: **English** (this document) · [Français](README.fr.md).*

[![Version](https://img.shields.io/badge/version-0.1.0-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only-blue)

**morfGateway relays, read-only, the data of the morfSystem services it discovers by capability.**

A client (Sillage Desktop, for instance) asks for "the provider of `photo_library`" instead of knowing
morfPhoto's address. The gateway listens to morfBeacon announcements, keeps the list of services seen on
the LAN and relays `GET` requests. No business logic, no copy of the data, no mandatory dependency:
without it, its clients carry on with their local sources.

Full contract (French): [docs/fr/API.md](docs/fr/API.md).

## Build

Needs **Qt 6** (Core, Network). morfBeacon is vendored under `third_party/morf/beacon`.

```sh
cmake --preset mingw        # or linux / linux-arm64
cmake --build --preset mingw
ctest --test-dir build-mingw
```

## Run

```sh
./build-mingw/service/morfgateway.exe
curl http://127.0.0.1:8795/api/v1/services
curl http://127.0.0.1:8795/api/v1/capabilities/photo_library/relay/api/v1/photos/summary
```

HTTP port: 8795 (`ports.allocations` in `morfTools/ecosystem.json`).

## Install as a service

```sh
sudo ./service.py install      # build if needed, install, start
sudo ./service.py update       # rebuild, replace the binary, restart
sudo ./service.py uninstall    # deregister, keeping the configuration
./service.py status
```

The service is declared in `service.json` (name, directories, configuration, purge categories).

## Documentation

French documentation in [`docs/fr/`](docs/fr/README.md).

## License

GPL-3.0-only - © 2026 morfredus.

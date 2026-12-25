# Changelog - morfGateway

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and
[semantic versioning](https://semver.org/).

Versions 0.x are test builds: each iteration under test bumps the patch number
(0.1.0, 0.1.1, ...) so the running build is identifiable.

## [0.1.2] - 2026-12-25

### Fixed

- morfBeacon 0.9.1: a service moved to another port returns to its preferred port once it is free.

## [0.1.1] - 2026-12-24

### Changed

- **The HTTP port is now a preference.** When it is taken, the service listens on the first
  free port in 8788-9199 and announces it through morfBeacon instead of failing to start.
  morfBeacon vendored 0.9.0.

## [0.1.0] - 2026-12-14

### Added

- Discovery of morfSystem services: listens to morfBeacon announcements (45454/UDP),
  keeps the table of services seen on the LAN, looked up by capability.
- Read-only HTTP relay (`GET /api/v1/services/{instance}/relay/...` and
  `GET /api/v1/capabilities/{capability}/relay/...`) with a LAN-only target guard and a
  relayable-path guard; forwards `Authorization`, `If-None-Match`, `Accept`; returns
  status, `Content-Type` and `ETag`.
- Announces the `gateway` capability; port 8795 registered in the parc registry.

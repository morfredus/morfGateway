# Changelog - morfGateway

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and
[semantic versioning](https://semver.org/).

Versions 0.x are test builds: each iteration under test bumps the patch number
(0.1.0, 0.1.1, ...) so the running build is identifiable.

## [0.1.0] - 2026-12-14

### Added

- Discovery of morfSystem services: listens to morfBeacon announcements (45454/UDP),
  keeps the table of services seen on the LAN, looked up by capability.
- Read-only HTTP relay (`GET /api/v1/services/{instance}/relay/...` and
  `GET /api/v1/capabilities/{capability}/relay/...`) with a LAN-only target guard and a
  relayable-path guard; forwards `Authorization`, `If-None-Match`, `Accept`; returns
  status, `Content-Type` and `ETag`.
- Announces the `gateway` capability; port 8795 registered in the parc registry.

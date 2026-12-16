# Contrat HTTP de morfGateway (`morfgateway/1`)

JSON UTF-8, clés en `snake_case`, erreurs `{ "error": "...", "detail": "..." }`.
**Lecture seule** : toute méthode autre que `GET` reçoit `405`.

| Route | Rôle |
|---|---|
| `GET /healthz` | `200 {"status":"ok"}` |
| `GET /status` | état, version, `metrics` (`listening`, `services_known`, `services_online`), `api` |
| `GET /api/v1/services[?capability=x]` | services vus sur le LAN (annonces morfBeacon) |
| `GET /api/v1/services/{instance}` | fiche d'un service (même hors ligne) |
| `GET /api/v1/services/{instance}/relay/{chemin}` | relais `GET` vers ce service |
| `GET /api/v1/capabilities/{capacité}/relay/{chemin}` | relais `GET` vers le premier fournisseur **en ligne** de la capacité (ordre d'instance) |

`{instance}` se passe encodé (`morfPhoto%40pi4fred`) ou tel quel.

## Fiche d'un service

```json
{ "instance": "morfPhoto@pi4fred", "app": "morfPhoto", "host": "pi4fred", "version": "0.25.0",
  "state": "ok", "role": "host", "address": "192.168.1.105", "status_port": 8793,
  "capabilities": ["photo_index", "photo_library"], "online": true, "age_s": 3 }
```

`online` : dernière annonce plus récente que `discovery.ttl_s` (60 s). Un service hors ligne
reste listé (`online: false`) mais n'est jamais relayé (`404 service_not_found`).

## Relais

- La cible n'est **jamais** donnée par le client : c'est l'adresse d'où l'annonce est partie plus
  le `status_port` annoncé. Les annonces venant d'une adresse hors LAN (privée, loopback,
  link-local, 100.64/10) sont ignorées.
- Chemins relayés : `status`, `healthz`, `api/...`. Le reste (`..`, `//`, antislash, caractères de
  contrôle) donne `400 path_not_relayable`.
- La chaîne de requête est transmise telle quelle. Trois en-têtes du client traversent :
  `Authorization` (la clé morfPhoto), `If-None-Match`, `Accept`. En retour : code, `Content-Type`
  et `ETag` du service (un `304` ou un `404` du service sont rendus tels quels).
- Pas de redirection suivie. Pas de `Access-Control-Allow-Origin` sur les relais.
- Erreurs propres à la passerelle : `404 service_not_found` / `no_provider`, `502
  upstream_unreachable` / `upstream_too_large`, `504 upstream_timeout`.

## Ce que la passerelle ne fait pas

Pas de métier (elle ne connaît aucun client ni les photos), pas d'écriture, pas de cache, pas de
stockage : la donnée reste chez son propriétaire. Elle n'est ni obligatoire ni centrale : un client
qui la perd retombe sur ses sources locales.

## Configuration (`/etc/morfsystem/morfgateway/morfgateway.json`)

`http_port` (8795), `bind_address`, `beacon.*`, `discovery.ttl_s`, `relay.timeout_ms`,
`relay.max_bytes`. Voir `config/morfgateway.example.json`.

# Architecture de morfGateway

```
Service (facade)
├── ModuleRegistry     -> agrège l'état des modules pour /status
│     └── DiscoveryModule  -> écoute 45454/UDP, tient la table des services (par instance)
├── HttpServer         -> API en lecture seule + relais GET (QNetworkAccessManager)
└── morfbeacon::Heartbeat -> annonce « gateway » sur le LAN
```

- **DiscoveryModule** observe seulement. Une annonce n'entre dans la table que si elle est un
  `morfbeacon/N` valide et vient d'une adresse du LAN (`GatewayRules.h`).
- **HttpServer** résout une instance ou une capacité, valide le chemin, puis relaie en asynchrone.
  Tout tourne sur le thread principal Qt, sans bloquer.
- **GatewayRules.h** : les trois règles pures (garde LAN, chemin relayable, lecture d'une annonce),
  testées sans réseau par `test/gateway-rules-test.cpp`.

Contrat HTTP : [API.md](API.md). Emplacements : [FILESYSTEM.md](FILESYSTEM.md).

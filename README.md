# Golf-Logger

Selbstgebauter OBD2-Dongle (ESP32-S3) für einen VW Golf 7.5 mit eigener iPhone-App: Live-Werte auf CarPlay, Fahrtenlog auf microSD, Auswertung in Azure. Privates Projekt, kein Produkt.

```
Golf (CAN 500 kbit/s) → ESP32-Dongle (microSD-Puffer) → BLE → iPhone-App (CarPlay) → HTTPS → Azure
```

## Inhalt

- [site/](site/): Projektseite mit Stand, Bestellliste, Aufbauanleitung und App-Prototyp. Online unter <https://maschoeller.github.io/golf-logger/>, lokal `site/index.html` im Browser öffnen
- [firmware/](firmware/): Programme für den ESP32: Logger und nachgebautes Motorsteuergerät für den Schreibtisch
- [hardware/](hardware/): Platinenplan als Daten und ein Prüfprogramm dafür. Nach Änderungen `node hardware/pruefe-platine.mjs` und `node hardware/schreibe-seite.mjs` ausführen

## Dokumentation

- [docs/stand.md](docs/stand.md): aktueller Stand, Meilensteine, offene Punkte
- [docs/entscheidungen.md](docs/entscheidungen.md): geltende Entscheidungen, Fahrzeug und Geräte
- [docs/hardware.md](docs/hardware.md): tatsächlich gekaufte Teile, Verdrahtung, Prüfungen vor dem ersten Anstecken
- [docs/konzept-v5.html](docs/konzept-v5.html): ausführliches Konzept vom 11.11.2026, überarbeitet am 22.12.2026 (im Browser öffnen)

Weicht das Konzept von den anderen Dateien ab, gelten die anderen Dateien.

Regeln für KI-Agenten stehen in [AGENTS.md](AGENTS.md).

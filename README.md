# Golf-Logger

Selbstgebauter OBD2-Dongle (ESP32-S3) für einen VW Golf 7.5 mit eigener iPhone-App: Live-Werte auf CarPlay, Fahrtenlog auf microSD, Auswertung in Azure. Privates Projekt, kein Produkt.

```
Golf (CAN 500 kbit/s) → ESP32-Dongle (microSD-Puffer) → BLE → iPhone-App (CarPlay) → HTTPS → Azure
```

## Dokumentation

- [docs/stand.md](docs/stand.md): aktueller Stand, Meilensteine, offene Punkte
- [docs/entscheidungen.md](docs/entscheidungen.md): geltende Entscheidungen, Fahrzeug und Geräte
- [docs/hardware.md](docs/hardware.md): tatsächlich gekaufte Teile, Verdrahtung, Prüfungen vor dem ersten Anstecken
- [docs/konzept-v5.html](docs/konzept-v5.html): ausführliches Konzept vom 11.11.2026, überarbeitet am 22.12.2026 (im Browser öffnen)

Weicht das Konzept von den anderen Dateien ab, gelten die anderen Dateien.

Regeln für KI-Agenten stehen in [AGENTS.md](AGENTS.md).

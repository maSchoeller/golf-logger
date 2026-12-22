# Projektstand

Stand: 22.12.2026

Alle Bauteile sind da, Code gibt es noch keinen.

- **M0 Mac und Konten:** Mac mini steht, Fernsteuerung per VNC funktioniert. Offen: SSH, Xcode mit kostenloser Apple-ID, danach CarPlay-Test mit einer Mini-App (erfundene Werte, ohne Dongle).
- **M1 Erste Werte (nächster Schritt):** Schaltung aufbauen, im Auto per USB am Laptop Drehzahl und Kühlmitteltemperatur lesen, Liste der unterstützten PIDs sichern. Braucht weder Mac noch Apple-Account.
- **M2:** eigenständiger Logger mit Abfrageplan, SD, Schlafmodus; Ruhestrom messen.
- **M3:** iPhone-App mit Hintergrund-BLE und Live Activity.
- **M4:** Azure-Ingest, Decoder, Datenbank.
- **M5:** Widgets, Tankbuch, lokale Mitteilungen; optional CarPlay-App und Push.
- **M6:** VW-spezifische Werte, Dashboard, MCP-Server.

## Offene Punkte

- CarPlay im Golf per Kabel oder kabellos?
- **Erkennung „Motor läuft“:** Das Konzept nutzt Spannung über 13 V. Fahrzeuge mit geregelter Lichtmaschine können auch während der Fahrt darunter liegen. In M1 den Spannungsverlauf messen, bevor die Schwelle in die Firmware kommt.
- **CarPlay-Test (M0), im Auto prüfen:** Erscheint die Live Activity mit kostenloser Apple-ID auf CarPlay, und zwar zuverlässig? Startet die Automation sie bei gesperrtem iPhone ohne Rückfrage? Klappt die Neuinstallation per WLAN ohne Eingriff?

# Golf-Logger

Eigener OBD2-Dongle, iPhone-App mit CarPlay und Azure-Dienst für ein einzelnes Auto und einen einzelnen Nutzer. Das ausführliche Konzept steht in `docs/konzept-v5.html`, die Hardware in `docs/hardware.md`.

## Fahrzeug und Geräte

- VW Golf Variant 7.5 (MQB), Bj. 2019, Benziner 1.5 TSI ACT OPF, 130 PS / 96 kW, Schaltgetriebe. Motorcode vermutlich DACA, beim ersten Auslesen bestätigen.
- iPhone 17 Pro.
- Entwicklung: Windows-Rechner für Firmware und Backend, Mac mini M6 (16 GB / 256 GB, ohne Bildschirm) für die App.

## Feste Regeln

- **Nur lesen.** Erlaubt sind OBD Mode 01/03/07/09 sowie UDS 0x22 und 0x19. Schreibende Dienste (auch das Löschen von Fehlercodes) sind im Code gesperrt.
- **Bus nicht wecken.** Bei abgestelltem Auto keine Anfragen senden, sonst wachen Steuergeräte auf und die Batterie leert sich.
- **Rohdaten speichern, in der Cloud decodieren.** Der Dongle schreibt Zeitstempel, laufende Nummer, Quelle (PID/DID) und Rohbytes. So lassen sich alte Fahrten später neu auswerten.
- **Keine Geheimnisse ins Repo:** keine Apple-Schlüssel, Zertifikate, Azure-Zugänge oder BLE-Schlüssel. Auch keine echten Fahrten, GPS-Spuren oder die Fahrgestellnummer einchecken.

## Entscheidungen

- **Hardware:** ESP32-S3 direkt am CAN-Bus statt ELM327.
- **Datenweg:** Dongle → BLE → iPhone → Azure. Das Heim-WLAN reicht nicht bis zum Auto. Die microSD puffert Fahrten ohne iPhone.
- **App:** nativ in Swift (SwiftUI, CoreBluetooth, ActivityKit, WidgetKit, CarPlay), Xcode-Projekt per XcodeGen.
- **Verworfen:** PWA (kein Web Bluetooth in Safari), LTE-M-Modem im Dongle, React Native/Expo.
- **Apple Developer Program (99 €/Jahr) ist nötig**, auch mit den EU-Regeln.
- **CarPlay in Stufen:** 1. Live Activity (ohne Sondergenehmigung), 2. Widget, 3. eigene CarPlay-App mit Driving-Task-Entitlement. Apple kann den Antrag ablehnen, deshalb darf nichts von Stufe 3 abhängen.
- **Firmware:** PlatformIO, ESP-IDF, TWAI-Treiber, NimBLE.
- **Backend:** Azure Container Apps (.NET), Blob Storage, PostgreSQL, Static Web Apps. Ob TimescaleDB verfügbar ist, vor dem Anlegen prüfen.

## Geplante Struktur

Ordner erst anlegen, wenn dort gearbeitet wird: `firmware/`, `ios/`, `backend/`, `web/`.

## Stand (22.12.2026)

Alle Bauteile sind da, Code gibt es noch keinen.

- **M0 Mac und Konten:** Mac mini steht, Fernsteuerung per VNC funktioniert. Offen: SSH, Xcode, Apple Developer Program, CarPlay-Antrag.
- **M1 Erste Werte (nächster Schritt):** Schaltung aufbauen, im Auto per USB am Laptop Drehzahl und Kühlmitteltemperatur lesen, Liste der unterstützten PIDs sichern. Braucht weder Mac noch Apple-Account.
- **M2:** eigenständiger Logger mit Abfrageplan, SD, Schlafmodus; Ruhestrom messen.
- **M3:** iPhone-App mit Hintergrund-BLE und Live Activity.
- **M4:** Azure-Ingest, Decoder, Datenbank.
- **M5:** CarPlay-App, Widgets, Tankbuch, Push.
- **M6:** VW-spezifische Werte, Dashboard, MCP-Server.

## Offene Punkte

- CarPlay im Golf per Kabel oder kabellos?
- **Erkennung „Motor läuft“:** Das Konzept nutzt Spannung über 13 V. Fahrzeuge mit geregelter Lichtmaschine können auch während der Fahrt darunter liegen. In M1 den Spannungsverlauf messen, bevor die Schwelle in die Firmware kommt.
- Live Activities erscheinen laut einem Testbericht nicht immer zuverlässig auf CarPlay. In M3 früh im Auto prüfen.

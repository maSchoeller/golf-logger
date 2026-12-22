# Entscheidungen

Geltende technische Entscheidungen und Rahmenbedingungen. Weicht `konzept-v5.html` davon ab, gilt diese Datei.

## Fahrzeug und Geräte

- VW Golf Variant 7.5 (MQB), Bj. 2019, Benziner 1.5 TSI ACT OPF, 130 PS / 96 kW, Schaltgetriebe. Motorcode vermutlich DACA, beim ersten Auslesen bestätigen.
- iPhone 17 Pro.
- Entwicklung: Windows-Rechner für Firmware und Backend, Mac mini M6 (16 GB / 256 GB, ohne Bildschirm) für die App.

## Technik

- **Hardware:** ESP32-S3 direkt am CAN-Bus statt ELM327.
- **Datenweg:** Dongle → BLE → iPhone → Azure. Das Heim-WLAN reicht nicht bis zum Auto. Die microSD puffert Fahrten ohne iPhone.
- **App:** nativ in Swift (SwiftUI, CoreBluetooth, ActivityKit, WidgetKit, CarPlay), Xcode-Projekt per XcodeGen.
- **Verworfen:** PWA (kein Web Bluetooth in Safari), LTE-M-Modem im Dongle, React Native/Expo.
- **Apple-Account:** Start mit kostenloser Apple-ID (Personal Team). Das Apple Developer Program (99 €/Jahr) ist optional, Entscheidung nach dem CarPlay-Test im Auto. Folgen ohne Bezahl-Account:
  - Installierte App läuft nur 7 Tage, dann neu installieren. Der Mac mini soll das per WLAN übernehmen (noch nicht erprobt).
  - Kein APNs-Push, kein iCloud, kein WeatherKit, kein TestFlight. Stattdessen lokale Mitteilungen. Hintergrundmodi, App Groups und Keychain Sharing gehen.
  - Keine eigene CarPlay-App (Stufe 3), auch nicht privat.
- **CarPlay in Stufen:** 1. Live Activity, 2. Widget (beide ohne Sondergenehmigung), 3. optional eigene CarPlay-App. Stufe 3 braucht Bezahl-Account und Driving-Task-Entitlement, das Apple ablehnen kann. Deshalb darf nichts von Stufe 3 abhängen.
- **Start der Live Activity:** Eine App im Hintergrund darf sie nicht einfach starten, auch nicht bei BLE-Verbindung. Geplant ist eine Kurzbefehle-Automation „CarPlay verbunden“, die einen `LiveActivityIntent` ausführt. Aktualisieren und Beenden geht aus dem Hintergrund.
- **Firmware:** PlatformIO, ESP-IDF, TWAI-Treiber, NimBLE.
- **Backend:** Azure Container Apps (.NET), Blob Storage, PostgreSQL, Static Web Apps. Ob TimescaleDB verfügbar ist, vor dem Anlegen prüfen.

## Geplante Struktur

Ordner erst anlegen, wenn dort gearbeitet wird: `firmware/`, `ios/`, `backend/`, `web/`.

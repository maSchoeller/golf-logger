# Entscheidungen

Geltende technische Entscheidungen und Rahmenbedingungen. Weicht `konzept-v5.html` davon ab, gilt diese Datei.

## Fahrzeug und Geräte

- VW Golf Variant 7.5 (MQB), Bj. 2019, Benziner 1.5 TSI ACT OPF, 130 PS / 96 kW, Schaltgetriebe. Motorcode vermutlich DPBA (Ausführung mit Partikelfilter), beim ersten Auslesen bestätigen.
- iPhone 17 Pro. CarPlay ist im Golf kabelgebunden und läuft über einen nachgerüsteten Funkadapter.
- Das Auto steht höchstens ein bis zwei Wochen. Bei längerer Pause wird der Dongle abgesteckt.
- Entwicklung: Windows-Rechner für Firmware und Backend, Mac mini M6 (16 GB / 256 GB, ohne Bildschirm) für die App.

## Technik

- **Hardware:** ESP32-S3 direkt am CAN-Bus statt ELM327. Aufbau auf Streifenraster, keine eigene Leiterplatte.
- **Reihenfolge:** erst Schreibtisch, dann Auto mit losen Kabeln, dann löten. Gelötet wird, wenn die ersten Werte aus dem Auto kommen.
- **Betrieb nur bei eingeschaltetem Auto:** Pin 16 der OBD-Buchse führt immer Strom, der Dongle merkt also nicht von selbst, dass das Auto aus ist. „Motor läuft“ erkennt er an der Drehzahl, nicht an der Spannung: Die 13-V-Schwelle aus dem Konzept ist bei geregelter Lichtmaschine unzuverlässig.
- **Abziehen:** nach jeder Fahrt, bis Ruhestrom, Alarmanlage und eine Nacht im Stand geprüft sind.
- **Strom sparen im Stand** (Transistoren, Umbau des CAN-Moduls) ist zurückgestellt bis M2. Für die ersten Werte spielt es keine Rolle.
- **Datenweg:** Dongle → BLE → iPhone → Azure. Das Heim-WLAN reicht nicht bis zum Auto. Die microSD puffert Fahrten ohne iPhone.
- **Bluetooth-Kopplung:** so bequem wie möglich, ohne Code und ohne Knopfdruck, einmal koppeln und merken. In Kauf genommen: Wer beim Koppeln in Funkreichweite ist, könnte mitlesen. Ins Auto schreiben kann der Dongle ohnehin nicht. Firmware-Updates gehen deshalb nur per USB.
- **App:** nativ in Swift (SwiftUI, CoreBluetooth, ActivityKit, WidgetKit, CarPlay), Xcode-Projekt per XcodeGen.
- **Verworfen:** PWA (kein Web Bluetooth in Safari), LTE-M-Modem im Dongle, React Native/Expo.
- **Apple-Account:** Start mit kostenloser Apple-ID (Personal Team). Das Apple Developer Program (99 €/Jahr) ist optional, Entscheidung nach dem CarPlay-Test im Auto. Folgen ohne Bezahl-Account:
  - Installierte App läuft nur 7 Tage, dann neu installieren. Der Mac mini soll das per WLAN übernehmen (noch nicht erprobt).
  - Kein APNs-Push, kein iCloud, kein WeatherKit, kein TestFlight. Stattdessen lokale Mitteilungen. Hintergrundmodi, App Groups und Keychain Sharing gehen.
  - Keine eigene CarPlay-App (Stufe 3), auch nicht privat.
- **CarPlay in Stufen:** 1. Live Activity, 2. Widget (beide ohne Sondergenehmigung), 3. optional eigene CarPlay-App. Stufe 3 braucht Bezahl-Account und Driving-Task-Entitlement, das Apple ablehnen kann. Deshalb darf nichts von Stufe 3 abhängen.
- **Inhalt der Kachel:** Verbrauch der Fahrt, Kühlmittel, Batteriespannung. Mit einem neuen Wert alle 5–15 Sekunden rechnen, im Auto messen. Öltemperatur und Zylinderabschaltung bleiben draußen, bis eine funktionierende Kennung für diesen Motor gefunden ist.
- **Warnungen während der Fahrt** laufen über die Live Activity. Lokale Mitteilungen erscheinen ohne CarPlay-Berechtigung nur auf dem iPhone.
- **Gebaut wird die App auf dem Mac.** Unter Windows fehlt die Unterstützung für App Intents, damit ließe sich die Kachel nicht per Automation starten.
- **Start der Live Activity:** Eine App im Hintergrund darf sie nicht einfach starten, auch nicht bei BLE-Verbindung. Geplant ist eine Kurzbefehle-Automation „CarPlay verbunden“, die einen `LiveActivityIntent` ausführt. Aktualisieren und Beenden geht aus dem Hintergrund.
- **Firmware:** ESP-IDF v6.1.1 direkt (ohne PlatformIO), Treiber `esp_driver_twai`, später NimBLE. Die Protokoll-Logik ist reines C und wird auf dem PC getestet. ESP-IDF liegt unter `C:\Program Files (self-installed)\apps\esp-idf` und wird über den Windows-Kurznamen aufgerufen, weil der Compiler keine Leerzeichen im Pfad verträgt.
- **Backend:** Azure Container Apps (.NET), Blob Storage, PostgreSQL, Static Web Apps. Ob TimescaleDB verfügbar ist, vor dem Anlegen prüfen.

## Veröffentlichung

- Das Repository ist öffentlich, die Projektseite läuft über GitHub Pages (<https://maschoeller.github.io/golf-logger/>). Der Workflow `pages.yml` veröffentlicht `site/` bei jedem Push auf `main`, der `site/` oder `hardware/` ändert.
- Alles im Repo, auch der Git-Verlauf, ist damit für jeden lesbar. Private Daten dürfen deshalb gar nicht erst in einen Commit.

## Geplante Struktur

Vorhanden: `firmware/`, `hardware/` (Platinenplan), `site/` (Projektseite). Erst anlegen, wenn dort gearbeitet wird: `ios/`, `backend/`, `web/` (Auswertung in Azure).

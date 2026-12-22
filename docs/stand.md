# Projektstand

Stand: 22.12.2026

Die Firmware für die ersten Werte ist geschrieben und ihre Logik am PC getestet. Logger und Simulator bauen mit ESP-IDF v6.1.1, auf einem ESP32 gelaufen sind sie noch nicht. Gelötet ist noch nichts.

- **M0 Mac und Konten:** Mac mini steht im Zimmer. Offen: SSH, Xcode mit kostenloser Apple-ID, danach CarPlay-Test mit einer Mini-App (erfundene Werte, ohne Dongle). Blockiert M1 nicht.
- **M1 Erste Werte (jetzt):** (a) Selbsttest mit einem ESP32 und einem CAN-Modul, (b) Schreibtischtest mit dem zweiten ESP32 als nachgebautem Motorsteuergerät, (c) im Auto per USB am Laptop Drehzahl und Kühlmitteltemperatur lesen und die Liste der unterstützten PIDs sichern. Braucht weder Mac noch Apple-Account.
- **M2:** Platine löten, eigenständiger Logger mit Abfrageplan, SD, Schlafmodus; Ruhestrom, Alarmanlage und eine Nacht im Stand prüfen.
- **M3:** iPhone-App mit Hintergrund-BLE und Live Activity.
- **M4:** Azure-Ingest, Decoder, Datenbank.
- **M5:** Widgets, Tankbuch, lokale Mitteilungen; optional CarPlay-App und Push.
- **M6:** VW-spezifische Werte, Dashboard, MCP-Server.

Der UI-Entwurf der iPhone-App ist als klickbarer Prototyp in [site/app.html](../site/app.html), mit erfundenen Werten.

## Nächster Schritt

1. Logger auf den vorhandenen ESP32 aufspielen und prüfen, ob er startet und `hilfe` und `status` beantwortet. Dafür reicht das USB-Kabel, es muss nichts verkabelt sein ([firmware/README.md](../firmware/README.md)).
2. Zweiten ESP32-S3 und Dupont-Kabel abwarten (vom Nutzer bestellt am 22.12.2026).
3. Selbsttest, dann Schreibtischtest nach der Seite [Aufbau](../site/aufbau.html).

## Offene Punkte

- **Erkennung „Motor läuft“:** Drehzahl als Kriterium. Spannungsverlauf und OBD-Pin 1 (Zündung aus/an) in M1 messen.
- **Verkehr am OBD-Stecker:** Bei anderen MQB-Autos meldet sich das Gateway mit dem Frame 0x17F00010. Kommt bei Zündung an gar nichts, zuerst Kontakte und Verdrahtung prüfen.
- **Öltemperatur, Zylinderabschaltung, Partikelfilter:** keine bestätigte Kennung für diesen Motor bekannt.
- **CarPlay-Test (M0), im Auto prüfen:** Erscheint die Live Activity mit kostenloser Apple-ID auf CarPlay, auch über den Funkadapter? Startet die Automation sie bei gesperrtem iPhone ohne Rückfrage? Wie oft aktualisiert sich die Kachel? Klappt die Neuinstallation per WLAN ohne Eingriff?

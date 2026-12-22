# Golf-Logger

Eigener OBD2-Dongle, iPhone-App mit CarPlay und Azure-Dienst für ein einzelnes Auto und einen einzelnen Nutzer.

## Feste Regeln

- **Nur lesen.** Erlaubt sind OBD Mode 01/02/03/07/09 sowie UDS 0x22 und 0x19, dazu die ISO-TP-Flusskontrolle für lange Antworten. Alles andere ist im Code gesperrt, auch das Löschen von Fehlercodes. Es gibt genau eine Datei, die auf den CAN-Bus sendet.
- **Bus nicht wecken.** Der Dongle arbeitet nur, wenn das Auto an ist. Bei abgestelltem Auto keine Anfragen senden, sonst wachen Steuergeräte auf und die Batterie leert sich. Automatisch gesendet wird nur bei laufendem Motor, bei „Zündung an“ nur auf ausdrücklichen Befehl.
- **Rohdaten speichern, in der Cloud decodieren.** Der Dongle schreibt Zeitstempel, laufende Nummer, Quelle (PID/DID) und Rohbytes. So lassen sich alte Fahrten später neu auswerten.
- **Keine Geheimnisse ins Repo:** keine Apple-Schlüssel, Zertifikate, Azure-Zugänge oder BLE-Schlüssel. Auch keine echten Fahrten, GPS-Spuren oder die Fahrgestellnummer einchecken.

## Dokumentation

- [docs/stand.md](docs/stand.md): Meilensteine, nächster Schritt, offene Punkte. Vor jeder neuen Aufgabe lesen und nach Fortschritt aktualisieren.
- [docs/entscheidungen.md](docs/entscheidungen.md): Technik, Apple-Account, CarPlay, Fahrzeug, Ordnerstruktur. Lesen, bevor du Code schreibst oder Technik vorschlägst. Neue Entscheidungen kommen hierhin.
- [docs/hardware.md](docs/hardware.md): Teile, Pinbelegung, Prüfungen vor dem Anstecken. Lesen bei Firmware und Schaltung.
- [site/](site/): Projektseite für den Nutzer (Stand, Bestellliste, Aufbau, App-Prototyp). Bei Änderungen an Stand oder Hardware mitziehen.
- [docs/konzept-v5.html](docs/konzept-v5.html): ausführliches Konzept als Hintergrund. Bei Widersprüchen gelten die anderen Dateien.

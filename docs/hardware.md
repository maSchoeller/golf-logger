# Hardware

Stand der Bestellungen vom 21.11.2026. Ersetzt die Einkaufsliste aus `konzept-v5.html`. Vor dem Aufbau mit den Teilen auf dem Tisch abgleichen.

## Teile

| Teil | Aufgabe | Abweichung vom Konzept |
|---|---|---|
| ESP32-S3-DevKitC-1 N16R8 | Rechner, CAN-Controller, BLE | |
| SN65HVD230-Modul (2 Stück) | CAN-Transceiver, eins „Auto“, eins „Werkbank“ | beschriften, nicht vertauschen |
| Traco TSR 1-2450 | 12 V → 5 V / 1 A, Eingang 6,5–36 V | ersetzt Pololu D24V10F5 |
| GY-521 (MPU-6050) | Beschleunigung, Drehrate | |
| SPI-microSD-Modul mit Pegelwandler | Fahrtenpuffer | |
| SanDisk High Endurance 32 GB | Speicherkarte | |
| OBD2-Splitter, flach, mit Schalter | eine Buchse wird abgeschnitten und angelötet | hat einen Schalter |
| Mini-Flachsicherung 1 A mit Halter | Absicherung Dauerplus | Aufdruck noch ungeprüft, auf dem Foto wirken die Sicherungen grünlich. Es muss 1 darauf stehen |
| Schottky-Diode 1N5819 | Verpolungsschutz | |
| TVS-Diode P6KE24A | Schutz gegen Spannungsspitzen | |
| Elko 100 µF / 50 V | Eingangspuffer | 50 V statt 35 V |
| Laborkarte 160×100 mm, Streifenraster | Trägerplatine, zuschneiden | Streifen statt Lochraster |
| ABS-Gehäuse MB2, 100×76×40 mm | Gehäuse | 40 mm hoch |

## Verdrahtung

| Von | Nach | Hinweis |
|---|---|---|
| OBD Pin 16 (Dauerplus) | Sicherung 1 A → 1N5819 → Traco VIN | Sicherung wenige cm hinter dem Stecker, nie über 2 A. Ring der 1N5819 zum Traco |
| hinter der 1N5819 | TVS-Diode und Elko gegen Masse | Ring der P6KE24A an Plus, Minusstreifen des Elkos an Masse, Elko direkt am Traco |
| OBD Pin 4 + 5 | GND gemeinsam | beide nutzen |
| OBD Pin 6 (CAN-High) | SN65HVD230 CANH | kurz und mit CANL verdrillt |
| OBD Pin 14 (CAN-Low) | SN65HVD230 CANL | |
| Traco VOUT (5 V) | ESP32 Pin 5V | über Stiftleiste mit Steckbrücke. Brücke ab, sobald USB steckt |
| ESP32 3V3 | SN65HVD230 VCC, GY-521 VCC | nie 5 V |
| Traco 5 V | microSD-Modul VCC | gilt für das vorhandene Modul mit Spannungsregler |
| GPIO 4 / GPIO 5 | CAN TX / CAN RX | gerade verbinden, nicht kreuzen |
| GPIO 10 / 11 / 12 / 13 | microSD CS / MOSI / SCK / MISO | |
| GPIO 8 / 9 / 6 | MPU-6050 SDA / SCL / INT | |
| GPIO 1 (ADC) | Spannungsteiler 100 kΩ / 22 kΩ | Abgriff hinter der 1N5819; 15 V ergeben ca. 2,7 V; 100 nF gegen Masse, kleine Schottky-Diode von GPIO 1 nach 3V3 |

Frei lassen: GPIO 33–37 (PSRAM), 0/3/45/46 (Startverhalten), 19/20 (USB), 43/44 (serielle Konsole), 38 und 48 (LED). GPIO 21 ist für die spätere Stromsparschaltung des CAN-Moduls reserviert.

Der geprüfte Platinenplan liegt in [hardware/platine.json](../hardware/platine.json), gezeichnet auf der Seite [Aufbau](../site/aufbau.html).

## Feste Regeln

- **Vor Starthilfe mit 24 V oder Booster den Dongle abziehen.** Die TVS-Diode leitet dann dauerhaft und wird sehr heiß.
- **Laptop am Auto nur im Akkubetrieb**, ohne Ladegerät. USB verbindet die Masse des Laptops mit der des Autos.
- **Löten nur bei abgezogenem Stecker.** Pin 16 führt immer Strom.
- **Nie Bremse, Airbag oder Lenkung abfragen.** Erlaubt sind nur Motor (7E0), Gateway (710) und Kombi (714) sowie die allgemeine OBD-Anfrage (7DF).
- **Vor Werkstattbesuchen abziehen.**

## Vor dem ersten Anstecken im Auto

- [ ] Am Modul „Auto“ ist der 120-Ω-Abschluss nicht aktiv: stromlos zwischen CANH und CANL gemessen, kein Wert um 120 Ω. Vermutlich reicht es, die zwei Stifte am Modul offen zu lassen. Der 10-kΩ-Widerstand am Modul ist nicht der Abschluss.
- [ ] Das Modul „Auto“ hat am Schreibtisch mit dem zweiten ESP32 Daten ausgetauscht
- [ ] Leiterbahnen der Streifenplatine an den nötigen Stellen getrennt
- [ ] Alle 16 Pins des aufgeschnittenen Splitters durchgeklingelt, unbenutzte Adern einzeln isoliert. Aderfarben sind nicht genormt.
- [ ] Pin 1 bei Zündung aus und an gemessen. Er kann geschaltete 12 V führen.
- [ ] Geklärt, welche Leitungen der Schalter am Splitter trennt
- [ ] Pin 16 hat keinen Kontakt zu irgendeinem anderen Pin
- [ ] Pinbelegung des Traco im Datenblatt geprüft, 5 V am Ausgang ohne ESP32 gemessen
- [ ] Gelöteter Dongle: USB und Bordnetz nie gleichzeitig verbunden. Vor USB aus dem Auto ziehen und die 5-V-Steckbrücke abnehmen

## Erster Test im Auto (M1)

ESP32 über USB am Laptop. Vom OBD-Kabel sind nur Masse, CANH und CANL verbunden, Pin 16 ist einzeln isoliert und nirgends angeschlossen. Die Bordspannung kommt in diesem Schritt über CAN (PID 42). Der Stromversorgungsteil folgt erst mit der gelöteten Platine.

## Noch nicht geprüft

- Ω-Werte beider CAN-Module, Aufdruck auf den Sicherungen (vor dem ersten Einsatz im Auto bzw. vor dem Löten nötig)
- Reihenabstand der Stiftleisten am eigenen ESP32-Board
- Ruhestrom: geschätzt 10–11 mA statt der geplanten 5 mA, in M2 messen
- Das ESP32-Modul ist nur bis 65 °C Umgebung freigegeben. Schattig einbauen, Chiptemperatur mitloggen.

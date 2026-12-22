# Hardware

Stand der Bestellungen vom 21.11.2026. Ersetzt die Einkaufsliste und den Spannungswandler aus `konzept-v5.html`. Vor dem Aufbau mit den Teilen auf dem Tisch abgleichen.

## Teile

| Teil | Aufgabe | Abweichung vom Konzept |
|---|---|---|
| ESP32-S3-DevKitC-1 N16R8 | Rechner, CAN-Controller, BLE | |
| SN65HVD230-Modul (2 Stück) | CAN-Transceiver, zweites zum Testen am Schreibtisch | |
| Traco TSR 1-2450 | 12 V → 5 V / 1 A, Eingang 6,5–36 V | ersetzt Pololu D24V10F5 |
| GY-521 (MPU-6050) | Beschleunigung, Drehrate | |
| SPI-microSD-Modul mit Pegelwandler | Fahrtenpuffer | |
| SanDisk High Endurance 32 GB | Speicherkarte | |
| OBD2-Splitter, flach, mit Schalter | eine Buchse wird abgeschnitten und angelötet | hat einen Schalter |
| Mini-Flachsicherung 1 A mit Halter | Absicherung Dauerplus | |
| Schottky-Diode 1N5819 | Verpolungsschutz | |
| TVS-Diode P6KE24A | Schutz gegen Spannungsspitzen | |
| Elko 100 µF / 50 V | Eingangspuffer | 50 V statt 35 V |
| Laborkarte 160×100 mm, Streifenraster | Trägerplatine, zuschneiden | Streifen statt Lochraster |
| ABS-Gehäuse MB2, 100×76×40 mm | Gehäuse | 40 mm hoch |

## Verdrahtung

| Von | Nach | Hinweis |
|---|---|---|
| OBD Pin 16 (Dauerplus) | Sicherung 1 A → 1N5819 → Traco VIN | hinter der 1N5819 TVS-Diode und Elko gegen Masse |
| OBD Pin 4 + 5 | GND gemeinsam | beide nutzen |
| OBD Pin 6 (CAN-High) | SN65HVD230 CANH | kurz und mit CANL verdrillt |
| OBD Pin 14 (CAN-Low) | SN65HVD230 CANL | |
| Traco VOUT (5 V) | ESP32 Pin 5V | nicht gleichzeitig mit USB verbinden, sonst Schottky-Diode dazwischen |
| ESP32 3V3 | SN65HVD230 VCC | |
| GPIO 4 / GPIO 5 | CTX / CRX | TWAI |
| GPIO 10 / 11 / 12 / 13 | microSD CS / MOSI / SCK / MISO | |
| GPIO 8 / 9 | MPU-6050 SDA / SCL | |
| GPIO 1 (ADC) | Spannungsteiler 100 kΩ / 22 kΩ | 15 V ergeben ca. 2,7 V; 100 nF gegen Masse |

GPIO 35–37 frei lassen: Beim N16R8 belegt sie das PSRAM.

## Vor dem ersten Anstecken im Auto

- [ ] 120-Ω-Abschlusswiderstand auf dem CAN-Modul fürs Auto ausgelötet (zwischen CANH und CANL kein Wert um 120 Ω messbar). Der Bus im Auto ist schon abgeschlossen.
- [ ] Leiterbahnen der Streifenplatine an den nötigen Stellen getrennt
- [ ] Belegung des aufgeschnittenen Splitters Pin für Pin durchgeklingelt. Aderfarben sind nicht genormt.
- [ ] Geklärt, welche Leitungen der Schalter am Splitter trennt
- [ ] Kein Kurzschluss zwischen Pin 16 und Pin 4/5
- [ ] Pinbelegung des Traco im Datenblatt geprüft, 5 V am Ausgang ohne ESP32 gemessen
- [ ] USB und Bordnetz nicht gleichzeitig verbunden

Für M1 am Laptop: ESP32 über USB versorgen und den 5-V-Ausgang des Traco abgeklemmt lassen. Masse, CANH und CANL bleiben verbunden.

# Firmware

Stufe M1: Werte aus dem Auto lesen, per USB am Laptop. Zwei Programme für zwei gleiche Boards (ESP32-S3 N16R8):

| Ordner | Aufgabe |
|---|---|
| `logger/` | kommt ans Auto, liest Werte |
| `simulator/` | bleibt auf dem Schreibtisch, spielt das Motorsteuergerät mit erfundenen Werten |
| `components/` | Teile, die beide nutzen (Protokoll, Konsole) |
| `host_test/` | Tests auf dem PC, ohne Board |

Verkabelung und Reihenfolge stehen auf der Seite [Aufbau](../site/aufbau.html). Beide Boards sind gleich verdrahtet: GPIO4 an `CAN TX`, GPIO5 an `CAN RX`, Modul an 3V3 und GND.

**Stand (22.12.2026):** Die Logik ist auf dem PC getestet. Beide Programme bauen mit ESP-IDF v6.1.1 ohne Fehler und Compiler-Warnungen. Auf einem Board gelaufen ist noch nichts.

## 1. ESP-IDF installieren (einmalig)

ESP-IDF ist die Entwicklungsumgebung des Chip-Herstellers. Auf dem Laptop ist das erledigt, es liegt unter `C:\Program Files (self-installed)\apps\esp-idf`.

Der Compiler verträgt keine Leerzeichen im Pfad. Deshalb verwenden Verknüpfung und Startskript den Windows-Kurznamen desselben Ordners (`C:\PR5769~1\apps\esp-idf`). Er ist auf jedem Rechner anders. Wird der Ordner umbenannt oder neu angelegt, kann er sich ändern, dann muss er dort nachgetragen werden.

Auf einem anderen PC in PowerShell. Ohne die Pfadangaben landet alles direkt auf `C:\`:

```powershell
$apps = 'C:\Program Files (self-installed)\apps'
New-Item -ItemType Directory -Force "$apps\esp-idf"
winget install Espressif.EIM-CLI --location "$apps\eim"
$ziel = (New-Object -ComObject Scripting.FileSystemObject).GetFolder("$apps\esp-idf").ShortPath
eim install -i v6.1.1 --target esp32s3 --do-not-track true -p $ziel --tool-install-folder-name "$ziel\tools" --tool-download-folder-name "$ziel\dist" --esp-idf-json-path "$ziel\tools" --activation-script-path-override "$ziel\tools"
```

Dieser Weg ist noch nicht am Stück getestet: Auf dem Laptop wurde nachträglich umgezogen. Steht in `$ziel` noch ein Leerzeichen, sind Kurznamen auf dem Laufwerk abgeschaltet, dann hier stoppen. Findet PowerShell `eim` nicht, ein neues Fenster öffnen und die Zeilen mit `$apps` und `$ziel` wiederholen. Im aktuellen Ordner bleibt eine `eim_config.toml` liegen, die gelöscht werden kann.

Zu laden sind höchstens etwa 1,8 GB, ausgepackt werden es mehrere GB. Danach liegt auf dem Desktop eine Verknüpfung, die eine PowerShell mit fertig eingerichtetem ESP-IDF öffnet. Alle `idf.py`-Befehle unten gehören in dieses Fenster. Fehlt die Verknüpfung, hilft auf dem Laptop `. 'C:\PR5769~1\apps\esp-idf\tools\Microsoft.v6.1.1.PowerShell_profile.ps1'`.

## 2. Bauen und aufspielen

Beim Aufspielen ist das Board **nicht** mit dem Auto verbunden.

```powershell
cd C:\_Data\01_sourcecode\github\golf-logger\firmware\logger
idf.py build
idf.py -p COM7 flash monitor
```

`COM7` durch den eigenen Anschluss ersetzen. Im Geräte-Manager unter „Anschlüsse (COM & LPT)“ ist es der Eintrag, der beim Anstecken neu dazukommt. Einträge mit „Bluetooth“ sind es nie. Für das zweite Board dasselbe in `firmware\simulator`.

Das Board hat zwei USB-Buchsen. Die Konsole läuft auf beiden, nimm die mit der Aufschrift `COM` oder `UART`. `monitor` öffnet die Konsole. Beenden mit Strg+], oder das Fenster schließen. Strg+T, dann Strg+L schreibt die Ausgabe in eine Datei mit.

## 3. Befehle des Loggers

Nach jedem Start hört der Logger nur zu. Er sendet erst nach `freigabe` und nie von allein.

| Befehl | Wirkung |
|---|---|
| `hilfe` | Übersicht |
| `status` | Modus, Zähler, letzter Neustart, Chiptemperatur |
| `hoeren` | 5 Sekunden zuhören, gehörte IDs mit Anzahl zeigen |
| `freigabe` | Du bestätigst: Zündung ist an. Der Logger prüft 2 Sekunden lang den Bus (erst nur zuhören, dann aktiv), danach ist Lesen für 10 Minuten erlaubt |
| `stopp` | Freigabe beenden |
| `pids` | welche Werte das Auto kennt |
| `wert 0C` | einen Wert lesen, hier die Drehzahl |
| `werte` | alle bekannten Werte einmal |
| `live` | jede Sekunde Drehzahl, Tempo, Kühlmittel und Spannung; Ende mit Enter oder einem neuen Befehl. Steht der Motor 5 Sekunden, endet auch die Freigabe. Zum Weiterlesen bei „Zündung an“ wieder `freigabe` |
| `fehler` | Fehlercodes lesen |
| `did 7E0 202F` | VW-eigenen Wert lesen: Steuergerät (`7E0` Motor, `710` Gateway, `714` Tacho) und Kennung |
| `selbsttest ja` | CAN-Modul prüfen, **nur ohne Auto** |

Die Freigabe endet von selbst nach 10 Minuten, nach drei unbeantworteten Fragen hintereinander, bei Fehlern auf dem CAN-Bus oder wenn während `live` der Motor ausgeht. Stellst du das Auto ohne `live` ab, vorher `stopp` eingeben: Bis zum Ende der Freigabe bestätigt der Logger sonst weiter Nachrichten auf dem Bus.

Einen Befehl für die Fahrgestellnummer gibt es absichtlich nicht. Sie weist dich als Halter aus. Auch `did` lehnt die bekannten Kennungen dafür ab (`F190` und `F802`). Was hinter unbekannten Kennungen steckt, weiß der Logger nicht: Sieh die Ausgabe durch, bevor du sie weitergibst.

### So sieht es aus

Selbsttest mit einem Board und einem Modul:

```text
selbsttest ja
Ich prüfe zuerst, ob wirklich niemand am Bus hängt ...
Selbsttest bestanden: Die Nachricht ging durch das CAN-Modul und kam richtig zurück.
```

Am Schreibtisch mit dem Simulator (`run.ps1 -Demo` zeigt das auf dem PC auch ohne Boards):

```text
freigabe
Einen Moment, ich prüfe den Bus ...
Freigegeben für 10 Minuten. Nur Lesebefehle sind möglich. Beenden mit: stopp
Achtung: Auf dem Bus ist es still. Am Schreibtisch normal, im Auto ein Zeichen für
Zündung aus oder schlechten Kontakt.
wert 0C
R;8304;4;7E0;01-0C;410C0E1C
  Drehzahl: 903 U/min
```

Die Zeile mit `R;` sind die Rohdaten: Millisekunden seit dem Start, laufende Nummer, gefragtes Steuergerät, Quelle (Dienst 01, PID 0C), Antwort in Hex. Damit lässt sich jeder Wert später neu berechnen.

### Befehle des Simulators

`motor an`, `motor aus`, `stumm an` (empfängt, antwortet aber nicht), `stumm aus`. Eine lange Antwort in mehreren Teilen übst du mit `did 7E0 F187` am Logger. Der Simulator gehört nie ans Auto.

## 4. Tests auf dem PC

```powershell
cd C:\_Data\01_sourcecode\github\golf-logger\firmware\host_test
powershell -ExecutionPolicy Bypass -File .\run.ps1
```

Braucht nur Visual Studio mit „Desktopentwicklung mit C++“. Am Ende muss `100% tests passed` stehen. Vor jedem Aufspielen einmal laufen lassen.

## Warum der Logger nichts verstellen kann

- Nur [can_gate.c](logger/components/can_gate/can_gate.c) darf senden. Ein Test durchsucht den Quelltext und schlägt an, wenn eine zweite Datei den CAN-Treiber benutzt.
- Direkt vor dem Senden prüft [tx_allow_list.c](components/obd_core/tx_allow_list.c) jede Nachricht. Erlaubt sind nur die Lesedienste 01, 02, 03, 07, 09, 19 und 22 an vier feste Adressen, dazu „bitte weitersenden“ bei langen Antworten. Fehlercodes löschen, Codieren und Stellgliedtests sind gesperrt.
- Hängt sich das Programm auf, startet der Watchdog das Board neu, und es hört wieder nur zu.

## Was noch fehlt

SD-Karte, Schlafmodus, Bluetooth und WLAN kommen später. Ohne Schlafmodus zieht das Board dauernd Strom: nach jeder Messung abstecken. Der PSRAM bleibt ungenutzt.

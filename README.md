# Estlcam Remote Control – Arduino

Eigenbau-Fernbedienung für **Estlcam** auf Basis eines Arduino Nano mit ATmega328P. Die Firmware kommuniziert über die I²C-Schnittstelle des Estlcam-Klemmenadapters und bindet lokale Bedienelemente ein.

## Funktionen

- Estlcam-Handrad-Protokoll mit Identifikation, Challenge-Antwort, Datenframes, Frame-Zähler und Prüfsumme
- Großes CNC-Handrad (60 mm, 100 PPR) direkt am Estlcam-Klemmenadapter
- Separate Drehgeber für Feed- und Spindle-Override
- 3-Achsen-Analogjoystick für X, Y und Z
- Drei Taster: Programm Start/Stopp, Spindel Ein/Aus und OK
- 5-V-Versorgungsanzeige und LINK-LED für I²C-Kommunikation
- Serielle Diagnoseausgabe mit 115200 Baud

> **Hinweis zum Status:** Die LINK-LED zeigt I²C-Anfragen von Estlcam an. Das Handrad-Protokoll liefert der Fernbedienung keinen Maschinenstatus zurück. Die LED kann daher weder den tatsächlichen Programmzustand noch den realen Spindelzustand anzeigen.

## Hardware

### Hauptkomponenten

| Bauteil | Beschreibung |
|---|---|
| Controller | Arduino Nano, ATmega328P |
| Verbindung | Mini-DIN-6 zum Estlcam-Klemmenadapter |
| Haupt-Handrad | 60 mm, 100 PPR, 5 V, 6-polig |
| Override-Eingaben | 2 Drehgeber |
| Joystick | ZY-D300B-R4, 3 analoge Achsen |
| Taster | 3 Stück, Schließer gegen GND |
| Statusanzeigen | 5-V-LED und LINK-LED |

### Arduino-Pinbelegung

| Nano-Pin | Signal | Anschluss / Funktion |
|---|---|---|
| D2 | Feed-Encoder A | Drehgeber Vorschub |
| D3 | Feed-Encoder B | Drehgeber Vorschub |
| D4 | Spindle-Encoder A | Drehgeber Drehzahl |
| D5 | Spindle-Encoder B | Drehgeber Drehzahl |
| D6 | Programm-Taster | Taster zwischen D6 und GND |
| D7 | Spindel-Taster | Taster zwischen D7 und GND |
| D8 | OK-Taster | Taster zwischen D8 und GND |
| D9 | LINK-LED | LED-Ausgang, aktiv HIGH |
| A0 | Joystick X | Analog-Schleifer X |
| A1 | Joystick Y | Analog-Schleifer Y |
| A2 | Joystick Z | Analog-Schleifer Z |
| A4 / SDA | I²C SDA | Mini-DIN Pin 2 |
| A5 / SCL | I²C SCL | Mini-DIN Pin 5 |
| 5V | Versorgung | Versorgungsschiene / Mini-DIN Pin 3 |
| GND | Masse | Gemeinsame Masse / Mini-DIN Pin 1 |

Die beiden kleinen Override-Drehgeber und alle drei Taster verwenden die internen Pull-ups. Der jeweilige Schaltkontakt wird gegen GND geschaltet.

### Mini-DIN-6 zum Estlcam-Klemmenadapter

| Mini-DIN-Pin | Signal | Verbindung |
|---:|---|---|
| 1 | GND | Nano GND |
| 2 | SDA | Nano A4 / SDA |
| 3 | +5 V | Nano 5V |
| 4 | Encoder A | Direkt zum Estlcam-Klemmenadapter |
| 5 | SCL | Nano A5 / SCL |
| 6 | Encoder B | Direkt zum Estlcam-Klemmenadapter |

Der große 60-mm-Handrad-Encoder wird mit A/B direkt vom Estlcam-Klemmenadapter ausgewertet. Diese beiden Encoderleitungen werden nicht vom Nano eingelesen und sind nicht Teil des I²C-Datenframes.

**Versorgung:** Die 5-V-Leitung darf nicht durch zwei unabhängige 5-V-Netzteile gleichzeitig gespeist werden. Vor dem Anschluss sicherstellen, dass die Versorgung entsprechend dem tatsächlichen Aufbau nur aus einer Quelle erfolgt.

## LED-Anschluss

Beide LEDs erhalten einen eigenen Vorwiderstand von **330 Ω**.

| Anzeige | Anschluss | Verhalten |
|---|---|---|
| 5V | 5V → Vorwiderstand → LED → GND | Leuchtet bei vorhandener 5-V-Versorgung dauerhaft |
| LINK | D9 → Vorwiderstand → LED → GND | Leuchtet bei einer I²C-Anfrage von Estlcam für ca. 80 ms auf |

Die LINK-Aktivität wird im I²C-Callback lediglich vorgemerkt. Das Schalten der LED erfolgt anschließend in der normalen Hauptschleife.

## Verhalten der Eingaben

### Feed- und Spindle-Override

- Startwert beider Kanäle: 32768 (ungefähr 50 %)
- Änderung pro erkannter Rastung: 256
- Wertebereich: 0 bis 65535
- Die Drehrichtung kann bei Bedarf durch Vertauschen der A/B-Leitungen oder Anpassen der Quadraturtabelle geändert werden.

### Joystick

- X, Y und Z liegen an A0, A1 und A2.
- Beim Einschalten werden je Achse 32 Messungen zur Kalibrierung der Mittelstellung aufgenommen.
- Joystick während des Starts mittig halten.
- Totzone: 25 ADC-Schritte um die ermittelte Mitte.
- Ausgabeformat: 16 Bit, 0 bis 65535; Mittelstellung 32768.

### Taster

Alle drei Taster schalten gegen GND und werden mit internem Pull-up sowie 25 ms Entprellung ausgewertet.

| Taster | Pin | Estlcam-Datenbyte 2 |
|---|---:|---|
| Programm Start/Stopp | D6 | Bit 0 |
| Spindel Ein/Aus | D7 | Bit 1 |
| OK | D8 | Bit 3 |

Die Tasterbits sind aktiv LOW: nicht gedrückt = 1, gedrückt = 0.

## Firmware und Entwicklung

Die Firmware liegt separat im Verzeichnis `code/`. Das Projekt wird mit **Visual Studio Code** und **PlatformIO** entwickelt.

### Voraussetzungen

- Visual Studio Code
- PlatformIO IDE Extension
- Arduino Nano mit ATmega328P
- USB-Datenkabel und passender serieller Port

### Bauen und Hochladen

Das Verzeichnis `code/` in Visual Studio Code als PlatformIO-Projekt öffnen. Anschließend im PlatformIO-Terminal:

```bash
pio run
pio run --target upload
```

Serielle Diagnose starten:

```bash
pio device monitor
```

Die Baudrate ist auf **115200** eingestellt. Falls PlatformIO den Port nicht automatisch erkennt, kann er in `code/platformio.ini` ergänzt werden, zum Beispiel mit `upload_port = COM4` und `monitor_port = COM4`.

## Repository-Struktur

- `code/` – PlatformIO-Projekt und Firmware
- `docs/` – ergänzende Projektdokumentation und Protokollnotizen
- `hardware/` – Stücklisten und elektrische Unterlagen
- `3d/` – CAD-Modelle und Druckdateien
- `CHANGELOG.md` – dokumentierte Änderungen

Die Verzeichnisse `docs/`, `hardware/` und `3d/` sind für ergänzende Projektdateien vorgesehen.

## Protokollreferenz

Die Implementierung orientiert sich an der offiziellen Estlcam-Dokumentation:

- [Estlcam – Handrad / Klemmenadapter](https://www.estlcam.de/DIN_Detail.php)

## Entwicklungsstand

Die Funktionen in der obigen Übersicht sind im aktuellen Firmwarestand angelegt. Hardwaretests und weitere Anpassungen erfolgen schrittweise. Änderungen an Firmware und Dokumentation werden im [Changelog](CHANGELOG.md) festgehalten.

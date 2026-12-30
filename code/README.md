# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das PlatformIO-Projekt für den **Arduino Nano mit ATmega328P**. Die Firmware übernimmt die I²C-Kommunikation mit dem Estlcam-Klemmenadapter und liest die lokalen Bedienelemente ein.

Die allgemeine Projektbeschreibung, vollständige Verdrahtung und Hardwareübersicht stehen im [README des Repositorys](../README.md).

## PlatformIO

Konfiguration aus `platformio.ini`:

| Einstellung | Wert |
|---|---|
| Platform | `atmelavr` |
| Board | `nanoatmega328` |
| Framework | Arduino |
| Serielle Baudrate | 115200 |

Projekt aus diesem Verzeichnis öffnen und bauen:

```bash
pio run
```

Auf den Nano laden:

```bash
pio run --target upload
```

Serielle Ausgabe:

```bash
pio device monitor
```

## Estlcam-I²C-Protokoll

| Eigenschaft | Wert |
|---|---|
| Nano als | I²C-Slave |
| I²C-Adresse | `0x02` |
| I²C-Takt | 10 kHz |
| SDA | A4 |
| SCL | A5 |
| Empfang vom Estlcam-Adapter | 9 Byte |
| Antwort der Fernbedienung | 15 Byte |

Unterstützte Modi:

- Normaler Datenmodus
- Identifikation mit `Handrad 0001`
- Challenge-Antwort
- Seriennummernmodus

Der Antwortframe enthält 12 Datenbytes, ein Modusbyte, einen fortlaufenden Frame-Zähler und ein Prüfsummenbyte. Die Prüfsumme wird über die ersten 14 Bytes gebildet.

### Datenframe

| Byte(s) | Inhalt |
|---|---|
| 1 | Kennbyte `0xFF` |
| 2 | Tastenbits (aktiv LOW) |
| 3–4 | Feed-Override, Low-Byte zuerst |
| 5–6 | Spindle-Override, Low-Byte zuerst |
| 7–8 | Joystick X, Low-Byte zuerst |
| 9–10 | Joystick Y, Low-Byte zuerst |
| 11–12 | Joystick Z, Low-Byte zuerst |
| 13 | Modus |
| 14 | Frame-Zähler |
| 15 | Prüfsumme |

Die Byte-Nummerierung in dieser Tabelle beginnt bei 1.

## Firmware-Pinbelegung

| Nano-Pin | Funktion |
|---|---|
| D2 / D3 | Feed-Override-Drehgeber A/B |
| D4 / D5 | Spindle-Override-Drehgeber A/B |
| D6 | Programm Start/Stopp |
| D7 | Spindel Ein/Aus |
| D8 | OK |
| D9 | LINK-LED |
| A0 / A1 / A2 | Joystick X/Y/Z |
| A4 / A5 | I²C SDA/SCL |

Die Drehgeber und Taster verwenden interne Pull-ups und schalten gegen GND. Die LINK-LED an D9 ist aktiv HIGH und wird bei I²C-Anfragen für ca. 80 ms eingeschaltet.

## Laufzeitverhalten

- Override-Werte starten bei 32768 und ändern sich je Rastung um 256.
- Joystick-Mittelstellung wird beim Start aus je 32 Messungen bestimmt; Joystick dabei mittig halten.
- Die Joystick-Totzone beträgt 25 ADC-Schritte.
- Die drei Taster werden mit 25 ms Entprellzeit ausgewertet.
- Serielle Diagnoseausgabe erfolgt mit 115200 Baud.
- Die LINK-LED signalisiert I²C-Kommunikation, nicht den Maschinenzustand von Estlcam.

## Referenz

- [Offizielle Estlcam-Dokumentation zum Handrad](https://www.estlcam.de/DIN_Detail.php)

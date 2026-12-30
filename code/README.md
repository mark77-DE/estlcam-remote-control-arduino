# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt für einen Arduino Nano mit ATmega328P.

## Aktueller Stand: Estlcam-Protokoll-Grundlage

Die Firmware implementiert zunächst den I²C-Handshake mit dem Estlcam-Klemmenadapter:

- I²C-Slave-Adresse: `0x02`
- I²C-Takt: 10 kHz
- SDA: A4
- SCL: A5
- Empfangsframe: 9 Byte
- Sende-Frame: 15 Byte
- Identifikation: `Handrad 0001`
- Challenge-Modus und Seriennummernmodus werden ebenfalls beantwortet.
- Prüfsumme und laufender Frame-Zähler werden gemäß Estlcam-Spezifikation erzeugt.

Im normalen Datenmodus werden vorerst neutrale Standardwerte übertragen: nicht gedrückte Tasten, mittlere Override-Werte und mittig stehender Joystick. Die physischen Bedienelemente werden in den folgenden Schritten ergänzt.

## Mini-DIN-Belegung

| Pin | Signal | Arduino Nano |
|---:|---|---|
| 1 | GND | GND |
| 2 | SDA | A4 |
| 3 | +5 V | 5V |
| 4 | Encoder A | direkt zum Estlcam-Adapter |
| 5 | SCL | A5 |
| 6 | Encoder B | direkt zum Estlcam-Adapter |

Der große 60-mm-Handrad-Encoder wird über A/B direkt vom Estlcam-Adapter ausgewertet. Seine Impulse sind nicht Bestandteil des 15-Byte-I²C-Datenframes.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE verwenden.
3. Das Verzeichnis `code/` als PlatformIO-Projekt öffnen.
4. Environment `nanoatmega328` auswählen.
5. Firmware bauen und auf den Nano laden.

## Noch nicht implementiert

- Joystick-Abfrage und Kalibrierung
- Zwei Drehgeber als virtuelle Feed-/Speed-Override-Steller
- Drucktaster
- Erweiterte Status-/LED-Funktionen

## Protokollreferenz

Die Implementierung orientiert sich an der offiziellen Estlcam-Dokumentation:
https://www.estlcam.de/DIN_Detail.php

Eine zusätzliche Arduino-Referenzimplementierung ist:
https://github.com/MathPi14/Arduino-Estlcam-Handwheel-Communication

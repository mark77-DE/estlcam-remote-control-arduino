# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt für einen Arduino Nano mit ATmega328P.

## Aktueller Stand

Die Firmware implementiert den I²C-Handshake und die Datenübertragung mit dem Estlcam-Klemmenadapter:

- I²C-Slave-Adresse: `0x02`
- I²C-Takt: 10 kHz
- SDA: A4
- SCL: A5
- Empfangsframe: 9 Byte
- Sende-Frame: 15 Byte
- Identifikation: `Handrad 0001`
- Challenge-Modus und Seriennummernmodus werden ebenfalls beantwortet.
- Prüfsumme und laufender Frame-Zähler werden gemäß Estlcam-Spezifikation erzeugt.

## Bedienelemente am Arduino Nano

| Funktion | Arduino Nano | Anschluss |
|---|---|---|
| Feed-Override-Encoder A | D2 | Encoder A |
| Feed-Override-Encoder B | D3 | Encoder B |
| Spindle-Override-Encoder A | D4 | Encoder A |
| Spindle-Override-Encoder B | D5 | Encoder B |
| OK-Taster | D8 | Taster zwischen D8 und GND |
| Joystick X | A0 | Analogausgang X |
| Joystick Y | A1 | Analogausgang Y |
| Joystick Z | A2 | Analogausgang Z |

Die beiden kleinen Override-Encoder verwenden die internen Pull-ups. Der gemeinsame Anschluss der Encoder kommt an GND. Der OK-Taster verwendet ebenfalls den internen Pull-up und wird gegen GND geschaltet.

Beide Override-Werte starten bei 50 % (32768), ändern sich pro erkannter Rastung um 256 und werden auf den Bereich 0 bis 65535 begrenzt. Die Drehrichtung lässt sich bei Bedarf durch Vertauschen der A/B-Leitungen oder Ändern der Quadratur-Richtung umkehren.

Die serielle Diagnose läuft mit 115200 Baud und gibt Änderungen der Override-Werte sowie den Zustand des OK-Tasters aus.

## 3-Achsen-Analogjoystick

Der Joystick wird mit 5 V und GND versorgt. Die drei Potentiometer-Schleifer gehen auf A0 (X), A1 (Y) und A2 (Z). Beim Start ermittelt die Firmware die Mittelstellung aus jeweils 32 Messungen. Deshalb den Joystick beim Einschalten in Mittelstellung halten. Um die Mitte liegt eine Totzone von 25 ADC-Schritten. Die Werte werden auf 0 bis 65535 skaliert; die Mittelstellung entspricht 32768. Die drei Werte belegen im Estlcam-Datenframe die Bytes 7–12 (jeweils Low-Byte zuerst).

## Mini-DIN-Belegung zum Estlcam-Adapter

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

- Weitere Taster / LED-Funktionen

## Protokollreferenz

Die Implementierung orientiert sich an der offiziellen Estlcam-Dokumentation:
https://www.estlcam.de/DIN_Detail.php

Eine zusätzliche Arduino-Referenzimplementierung ist:
https://github.com/MathPi14/Arduino-Estlcam-Handwheel-Communication

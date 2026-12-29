# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE installieren bzw. aktivieren.
3. Dieses Verzeichnis (`code/`) als Projekt öffnen.
4. Board und Upload-Einstellungen in `platformio.ini` prüfen.

## Aktueller Stand: Encoder-Breadboardtest

In `src/main.cpp` befindet sich zunächst ein eigenständiger Test für zwei mechanische Inkrementalgeber (EC11-kompatibler Typ mit Drucktaster).

### Anschluss am Arduino Nano ATmega328P

| Signal | Encoder 1 | Encoder 2 |
|---|---:|---:|
| A | D2 | D5 |
| B | D3 | D6 |
| COM | GND | GND |
| Tasterkontakt 1 | vorerst nicht angeschlossen | vorerst nicht angeschlossen |
| Tasterkontakt 2 | vorerst nicht angeschlossen | vorerst nicht angeschlossen |

Die Eingänge A und B verwenden die internen Pull-up-Widerstände. Die beiden Tasterkontakte werden in diesem Test noch nicht ausgewertet.

**Achtung:** Die Pinbelegung A/B/COM am Bauteil muss vor dem Anschluss mit dem Multimeter identifiziert werden. Die mechanischen Gehäuselaschen sind nicht als COM-Pins vorauszusetzen.

### Test starten

1. Beide Encoder wie oben beschrieben anschließen.
2. Projekt in PlatformIO öffnen.
3. Firmware auf den Nano laden.
4. Seriellen Monitor mit **115200 Baud** öffnen.
5. Beide Drehgeber einzeln und gemeinsam drehen.

Die Ausgabe zeigt Encoder-Nummer, Drehrichtung, Anzahl erkannter Quadraturübergänge und Positionszähler. Eine Rastung kann mehrere Übergänge erzeugen; die angezeigten Schritte sind daher nicht automatisch Rastungen oder PPR.

Die Auswertung verwendet Pin-Change-Interrupts des ATmega328P für D2, D3, D5 und D6.

## Bestätigte Hardware

- Controller: Arduino Nano mit ATmega328P
- Taktfrequenz und Bootloader-Variante: noch zu verifizieren
- Zwei mechanische Inkrementalgeber mit Drucktaster

## Geplante spätere Funktionen

- Estlcam-I²C-Kommunikation
- Joystick-Erfassung und Kalibrierung
- Nutzung der beiden Encoder als Vorschub- und Drehzahlsteller
- Auswertung der Encoder-Drucktaster
- Konfiguration der Hardware-Pins

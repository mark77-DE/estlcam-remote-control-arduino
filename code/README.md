# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält ausschließlich das Arduino-/PlatformIO-Firmwareprojekt.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE installieren bzw. aktivieren.
3. Dieses Verzeichnis (`code/`) als Projekt öffnen.
4. Board und Upload-Einstellungen in `platformio.ini` prüfen.

## Aktueller Stand

Das Projektgerüst ist vorbereitet. Die Firmware ist noch nicht implementiert.

## Bestätigte Hardware

- Controller: Arduino Nano mit ATmega328P
- Taktfrequenz und Bootloader-Variante: noch zu verifizieren

Geplante Module:

- Estlcam-I²C-Kommunikation
- Joystick-Erfassung und Kalibrierung
- Eingabe-Encoder für Vorschub und Drehzahl
- Konfiguration der Hardware-Pins

**Hinweis:** Die aktuelle Boarddefinition ist zunächst für einen Arduino Nano mit ATmega328P vorgesehen. Taktfrequenz, Bootloader-Variante und konkrete Pinbelegung werden vor dem ersten Hardwaretest verifiziert.

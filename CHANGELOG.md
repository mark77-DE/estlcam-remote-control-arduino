# Changelog

Alle relevanten Änderungen an Firmware, Hardwaredefinition und Dokumentation werden hier festgehalten.

## Unreleased
- Temporarily simulate the OK button by alternating its protocol bit every two seconds to isolate Estlcam input handling.

- Temporären OK-Tastertest ergänzt: Arduino Nano D8, Taster gegen GND mit internem Pull-up; beim Drücken wird das OK-Bit im Estlcam-Datenframe gelöscht.
- Temporäre Simulation für Vorschub- und Drehzahl-Override ergänzt: beide 16-Bit-Werte laufen zyklisch auf und ab, gegeneinander phasenverschoben.
- Identifikations- und Seriennummern-Strings auf automatisch bestimmte Array-Größen umgestellt.
- MG996R-Servo-Prüfprogramm aus `code/src/main.cpp` entfernt; die Firmware ist wieder auf den Estlcam-Handradbetrieb ausgerichtet.
- Servo- und RobustQuadrature-Abhängigkeiten aus `code/platformio.ini` entfernt.
- I²C-Protokoll-Grundlage für Arduino Nano / ATmega328P ergänzt: Slave-Adresse 0x02, 10-kHz-Takt, 9-Byte-Empfang und 15-Byte-Antwort.
- Antworten für Identifikation (`Handrad 0001`), Challenge und Seriennummer implementiert.
- Prüfsummenberechnung und laufenden Frame-Zähler gemäß Estlcam-Spezifikation ergänzt.
- Im Datenmodus zunächst neutrale Werte für Tasten, Override-Kanäle und Joystick vorgesehen; die Hardwareeingänge werden schrittweise ergänzt.
- Nicht unterstützte Befehlsmodi werden ohne Ausgabe eines veralteten Antwortframes ignoriert.
- `code/README.md` auf den normalen Firmwarestand und die Estlcam-Protokollbelegung aktualisiert.

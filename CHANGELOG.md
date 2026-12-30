# Changelog

Alle relevanten Änderungen an Firmware, Hardwaredefinition und Dokumentation werden hier festgehalten.

## Unreleased
- README-Dokumentation überarbeitet: Projektübersicht, vollständige aktuelle Pinbelegung, Mini-DIN-Verdrahtung, LED-Anschluss, Eingabeverhalten, Estlcam-Datenframe sowie PlatformIO-Build- und Upload-Anleitung ergänzt; veraltete Hinweise auf noch nicht implementierte Taster/LEDs entfernt.
- Status-LEDs ergänzt: 5V-LED direkt an der Versorgung (mit Vorwiderstand); LINK-LED an D9 signalisiert jede I²C-Anfrage von Estlcam mit einem ca. 80-ms-Impuls. Die LED-Ansteuerung erfolgt außerhalb der I²C-Callbacks in `loop()`.
- Zwei zusätzliche Taster integriert: Programm Start/Stopp an D6 (Estlcam-Datenbyte 2, Bit 0) und Spindel Ein/Aus an D7 (Bit 1); OK an D8 (Bit 3) bleibt erhalten. Alle drei Eingänge nutzen INPUT_PULLUP, 25-ms-Entprellung und aktive-low-Protokollbits.
- Serielle Joystick-Diagnose ergänzt: Rohwerte von A0/A1/A2 und skalierte Estlcam-Werte werden alle 250 ms ausgegeben; Ausgabe erfolgt ausschließlich in loop(), nicht in I²C-Callbacks.
- 3-Achsen-Analogjoystick integriert: X=A0, Y=A1, Z=A2; Estlcam-Achswerte werden als 16-Bit-Werte in den Datenframe geschrieben.
- Mittelstellung beim Start über 32 Messungen je Achse kalibriert; Joystick beim Einschalten mittig halten.
- Totzone von 25 ADC-Schritten um die kalibrierte Mittelstellung ergänzt; Achswerte werden auf 0–65535 mit Mitte 32768 skaliert.
- Zwei Drehencoder als Feed- und Spindle-Override integriert: Feed D2/D3, Spindle D4/D5; beide Werte starten bei 50 %, werden in 256er-Schritten verändert und auf 0–65535 begrenzt.
- Physischer OK-Taster an D8 gegen GND integriert; interner Pull-up und 25-ms-Entprellung. Das Estlcam-OK-Bit (Byte 2, Bit 3) wird beim Drücken auf 0 gesetzt.
- Serielle Diagnoseausgabe mit 115200 Baud für Encoderwerte und OK-Taster ergänzt.
- Vorherige zyklische Simulation der Override-Werte und des OK-Tasters entfernt.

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

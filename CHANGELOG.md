# Changelog

Alle relevanten Änderungen an Firmware, Hardwaredefinition und Dokumentation werden hier festgehalten.

## Unreleased

- Encoder-Test um einen MG996R-Prüfantrieb erweitert: Servo an D9 bewegt Encoder 1 (A=D2, B=D3) wiederholt zwischen 50 und 130 Grad und zurück.
- Serielle Messausgabe ergänzt: Servo-Sollwinkel, Encoder-Positionsdelta, kumulierte Position sowie Hin-/Rueckweg-Bilanz.
- Servo-Versorgung und mechanische Sicherheits-/Aufbauhinweise in `code/README.md` dokumentiert; separate 5–6-V-Versorgung mit gemeinsamer Masse vorgeschrieben.
- Testhinweis ergänzt, dass der MG996R keine Präzisions-Winkelreferenz ist und die Rückkehrbilanz aussagekräftiger als eine exakt erwartete Schrittzahl pro Servoschritt ist.
- Selbst geschriebene 2-ms-Entprellung und Quadratur-Zustandsmaschine im Encoder-Diagnosetest durch RobustQuadrature 0.1.1 (Daniel Wagenaar, MIT-Lizenz) ersetzt.
- Encoder 1 wird mit `RobustQuadrature::One<2, 3>` interruptgesteuert ausgewertet; ein vollständiger Quadraturzyklus ergibt einen Positionsschritt.
- Initialisierungsfehler in RobustQuadrature 0.1.1 im Firmware-Setup umgangen: Die internen Startzustände beider Kanäle werden nach dem Bibliothekskonstruktor anhand der tatsächlichen Pinpegel gesetzt.
- Serielle Ausgabe auf Positionsänderungen und eine Positionsstatistik reduziert; Testablauf für langsame, schnelle und umkehrende Drehung dokumentiert.
- PlatformIO-Abhängigkeit auf das offizielle Repository https://github.com/wagenadl/RobustQuadrature.git ergänzt.
- Vorherige Diagnose mit 2-ms-Entprellung war bei einem Testlauf sauber, zeigte in einem späteren schnelleren Test jedoch ungültige Übergänge; deshalb Wechsel auf einen jittertoleranten Bibliotheksdecoder.
- Testanschluss und Messablauf in `code/README.md` dokumentiert; Encoder 2 und Drucktaster bleiben vorerst ungenutzt.
- Controller als Arduino Nano mit ATmega328P bestätigt; Taktfrequenz und Bootloader bleiben zu prüfen.
- Repository-Struktur für Firmware und ergänzende Projektunterlagen angelegt.
- PlatformIO-Grundgerüst unter `code/` vorbereitet.

# Changelog

Alle relevanten Änderungen an Firmware, Hardwaredefinition und Dokumentation werden hier festgehalten.

## Unreleased

- Eigenständigen Breadboard-Test für Encoder 1 ergänzt: einzelne A/B-Zustandswechsel werden zur Ermittlung der Rastungsfolge und möglicher Kontaktpreller protokolliert.
- Gültige und ungültige Quadraturübergänge sowie Statistik und Logpuffer-Überläufe werden getrennt gezählt.
- Zeitstempel in Millisekunden seit Firmwarestart für jeden erfassten A/B-Zustandswechsel ergänzt.
- Testanschluss und Messablauf in `code/README.md` dokumentiert; Encoder 2 und Drucktaster bleiben vorerst ungenutzt.
- Controller als Arduino Nano mit ATmega328P bestätigt; Taktfrequenz und Bootloader bleiben zu prüfen.
- Repository-Struktur für Firmware und ergänzende Projektunterlagen angelegt.
- PlatformIO-Grundgerüst unter `code/` vorbereitet.

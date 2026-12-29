# Changelog

Alle relevanten Änderungen an Firmware, Hardwaredefinition und Dokumentation werden hier festgehalten.

## Unreleased

- Eigenständigen Breadboard-Test für zwei mechanische Inkrementalgeber ergänzt.
- Encoder-Auswertung über ATmega328P-Pin-Change-Interrupts; Ausgabe von Drehrichtung, Übergangszahl und Positionszähler über den seriellen Monitor.
- Anschlussbelegung und Testablauf in `code/README.md` dokumentiert; Drucktaster bleiben im ersten Test ungenutzt.
- Controller als Arduino Nano mit ATmega328P bestätigt; Taktfrequenz und Bootloader bleiben zu prüfen.
- Repository-Struktur für Firmware und ergänzende Projektunterlagen angelegt.
- PlatformIO-Grundgerüst unter `code/` vorbereitet.

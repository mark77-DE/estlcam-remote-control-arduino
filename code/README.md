# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE installieren bzw. aktivieren.
3. Dieses Verzeichnis (`code/`) als Projekt öffnen.
4. Board und Upload-Einstellungen in `platformio.ini` prüfen.
5. PlatformIO lädt die Bibliothek RobustQuadrature beim ersten Build automatisch herunter.

## Aktueller Stand: Encoder-Test mit RobustQuadrature

In `src/main.cpp` befindet sich ein Diagnosetest für zunächst **einen** mechanischen Inkrementalgeber. Die bisherige selbst geschriebene 2-ms-Entprellung und Quadratur-Zustandsmaschine sind durch die Bibliothek **RobustQuadrature 0.1.1** von Daniel Wagenaar ersetzt.

Projekt und Lizenz: https://github.com/wagenadl/RobustQuadrature (MIT)

### Anschluss

| Signal | Arduino Nano |
|---|---:|
| A | D2 |
| B | D3 |
| COM | GND |
| Tasterkontakte | nicht angeschlossen |

Die Eingänge verwenden die internen Pull-up-Widerstände. Encoder 2 (D5/D6) bleibt bei diesem Test unbenutzt. Die Pinbelegung A/B/COM am Bauteil muss vor dem Anschluss mit dem Multimeter identifiziert werden.

### Test starten

1. Encoder 1 wie oben beschrieben anschließen.
2. Firmware auf den Nano laden. Beim ersten Build lädt PlatformIO RobustQuadrature herunter.
3. Seriellen Monitor mit **115200 Baud** öffnen.
4. Den Encoder langsam mehrere Rastungen vorwärts und rückwärts drehen.
5. Den Test mit zügiger Drehung und abrupten Richtungswechseln wiederholen.
6. Prüfen, ob jede Rastung genau einen Positionsschritt erzeugt und die Position nach gleich vielen Rastungen vor und zurück wieder auf den Ausgangswert zurückkehrt.

Die Bibliotheksklasse `RobustQuadrature::One<2, 3>` zählt einen vollständigen Quadraturzyklus als einen Schritt. Das passt zu unserem bisherigen Messbild mit vier A/B-Übergängen je Rastung. Die Bibliothek erfasst die Signale interruptgesteuert und ist speziell auf Jitter durch mechanische Kontakte ausgelegt. Sie verwendet keine zeitbasierte 2-ms-Entprellung.

Die Ausgabe zeigt jede Positionsänderung mit Zeitstempel und eine Positionsstatistik ungefähr einmal pro Sekunde. Das Vorzeichen der Drehrichtung hängt von der A/B-Verdrahtung ab; entscheidend für den Test sind konsistente Schritte und die Rückkehr zur Ausgangsposition.

### Hinweis zur Bibliotheksinitialisierung

In der geprüften Version 0.1.1 enthält der `Base`-Konstruktor einen Initialisierungsfehler: `stateA` wird zweimal gesetzt, `stateB` nicht. Die Firmware setzt deshalb beide internen Startzustände in `setup()` anhand der tatsächlichen Pinpegel korrekt. Das ist ein gezielter Workaround für diese Bibliotheksversion und sollte bei einem Bibliotheksupdate erneut geprüft werden.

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

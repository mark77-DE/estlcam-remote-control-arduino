# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE installieren bzw. aktivieren.
3. Dieses Verzeichnis (`code/`) als Projekt öffnen.
4. Board und Upload-Einstellungen in `platformio.ini` prüfen.

## Aktueller Stand: Rastungs- und Prelltest für Encoder 1

In `src/main.cpp` befindet sich ein Diagnosetest für zunächst **einen** mechanischen Inkrementalgeber.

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
2. Firmware auf den Nano laden.
3. Seriellen Monitor mit **115200 Baud** öffnen.
4. Den Encoder langsam genau eine Rastung drehen und kurz warten.
5. Das gleiche in Gegenrichtung wiederholen.
6. Den Test anschließend mit mehreren Rastungen und etwas schnellerer Drehung wiederholen.

Jeder erkannte A/B-Zustandswechsel wird einzeln protokolliert, zum Beispiel `[1234 ms] A/B 00 -> 01`. Der Zeitstempel wird beim Erfassen des Ereignisses mit `millis()` aufgenommen und zeigt die Zeit seit dem Start der Firmware in Millisekunden. Gültige Übergänge werden mit `+1` oder `-1` markiert. Zustandswechsel, bei denen beide Bits gleichzeitig wechseln, erscheinen als `UNGUELTIG`. Eine Statistikzeile erscheint ungefähr einmal pro Sekunde.

Die Firmware zählt noch keine Rastungen und enthält bewusst keine Entprellung. So können wir zuerst die tatsächliche Kontaktfolge und mögliches Prellen beobachten. Die Logzeilen werden gepuffert; falls der Puffer voll läuft, wird die Zahl verlorener Logzeilen angezeigt.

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

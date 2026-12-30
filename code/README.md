# Firmware – Estlcam Remote Control

Dieses Verzeichnis enthält das Arduino-/PlatformIO-Firmwareprojekt.

## Entwicklungsumgebung

1. Visual Studio Code öffnen.
2. PlatformIO IDE installieren bzw. aktivieren.
3. Dieses Verzeichnis (`code/`) als Projekt öffnen.
4. Board und Upload-Einstellungen in `platformio.ini` prüfen.
5. PlatformIO lädt die Bibliothek RobustQuadrature beim ersten Build automatisch herunter.

## Aktueller Stand: Encoder-Test mit MG996R-Prüfantrieb

In `src/main.cpp` befindet sich ein Test für einen mechanischen Inkrementalgeber, der über einen MG996R-Servo bewegt wird. Die Encoder-Auswertung erfolgt mit **RobustQuadrature 0.1.1** von Daniel Wagenaar (MIT-Lizenz).

Projekt und Lizenz: https://github.com/wagenadl/RobustQuadrature

### Anschluss

| Signal | Arduino Nano |
|---|---:|
| Encoder A | D2 |
| Encoder B | D3 |
| Encoder COM | GND |
| Servo-Signal | D9 |
| Servo-Versorgung + | separates stabiles 5–6-V-Netzteil |
| Servo-GND | Netzteil-GND und Arduino-GND gemeinsam |

**Den MG996R nicht aus dem 5-V-Pin des Nano versorgen.** Der Servo benötigt eine separate, ausreichend belastbare 5–6-V-Versorgung. Netzteil-GND und Arduino-GND müssen verbunden sein. Die Servo-Signalleitung kommt an D9.

Die Pinbelegung A/B/COM am Encoder muss vor dem Anschluss mit dem Multimeter identifiziert werden. Die beiden Tasterkontakte bleiben unbenutzt.

### Mechanischer Aufbau und Sicherheit

- Servoarm und Encoderachse möglichst fluchtend und spielfrei verbinden.
- Vor dem Einschalten den Servo auf die mittlere Stellung (90 Grad) fahren lassen bzw. die Mechanik passend dazu montieren.
- Der Test bewegt den Servo nur zwischen 50 und 130 Grad. Diese Grenzen bei Bedarf an den mechanischen Aufbau anpassen.
- Gestänge und Servoarm freihalten; der MG996R hat genügend Kraft, um kleine Encodergehäuse oder Achsen bei einer Blockade zu beschädigen.
- Nicht gegen mechanische Anschläge fahren lassen. Bei ungewöhnlichen Geräuschen, starkem Brummen oder Blockade sofort die Versorgung trennen.

### Testablauf

1. Encoder 1 an D2/D3 anschließen.
2. Servo-Signalleitung an D9 anschließen und Servo separat versorgen; gemeinsame Masse herstellen.
3. Mechanische Kopplung prüfen und den Servoarm so montieren, dass die Mittelstellung des Servos zur Encoderstellung passt.
4. Firmware auf den Nano laden.
5. Seriellen Monitor mit **115200 Baud** öffnen.
6. Der Servo fährt wiederholt von 50 auf 130 Grad und zurück, in 5-Grad-Schritten.
7. Für jeden Schritt werden Servo-Sollwinkel, Encoder-Delta und kumulierte Encoderposition ausgegeben.

Die Klasse `RobustQuadrature::One<2, 3>` zählt einen vollständigen Quadraturzyklus als einen Schritt. Bei 20 Rastungen pro Umdrehung sind rechnerisch etwa 80 elektrische Zustandsübergänge bzw. 20 vollständige Quadraturzyklen pro 360 Grad zu erwarten. Der Servoweg von 80 Grad entspricht idealisiert etwa 4,4 Rastungen; wegen der Rastphase am Start und der begrenzten Winkelgenauigkeit des Servos muss die Schrittzahl eines einzelnen Sweeps nicht exakt 4 oder 5 betragen.

Wichtiger als ein exakter Sollwert pro 5-Grad-Schritt ist zunächst:
- gleichmäßige, plausible Positionsänderung beim Hinweg,
- entgegengesetzte Positionsänderung beim Rückweg,
- Rückkehr nahe zur Ausgangsposition nach einem vollständigen Hin- und Rücklauf,
- keine auffälligen Aussetzer bei wiederholten Durchläufen.

Der MG996R ist kein kalibrierter Präzisions-Drehtisch. Dieser Aufbau prüft die zuverlässige Encoder-Erfassung unter wiederholter Bewegung, ist aber keine metrologische Prüfung der absoluten Impulszahl.

### RobustQuadrature-Hinweis

In der geprüften Version 0.1.1 enthält der `Base`-Konstruktor einen Initialisierungsfehler: `stateA` wird zweimal gesetzt, `stateB` nicht. Die Firmware setzt deshalb beide internen Startzustände in `setup()` anhand der tatsächlichen Pinpegel korrekt. Bei einem Bibliotheksupdate erneut prüfen.

## Bestätigte Hardware

- Controller: Arduino Nano mit ATmega328P
- Taktfrequenz und Bootloader-Variante: noch zu verifizieren
- Encoder: mechanischer Inkrementalgeber mit Drucktaster, 20 Rastungen pro Umdrehung
- Servo für den Test: MG996R

## Geplante spätere Funktionen

- Zweiter Encoder als weiterer virtueller Potentiometersteller
- Estlcam-I²C-Kommunikation
- Joystick-Erfassung und Kalibrierung
- Nutzung der Encoder als Vorschub- und Drehzahlsteller
- Auswertung der Encoder-Drucktaster
- Konfiguration der Hardware-Pins

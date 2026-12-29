#include <Arduino.h>
#include <RobustQuadrature.h>

// Diagnosetest für Encoder 1 am Arduino Nano / ATmega328P.
// Encoder-COM an GND, A an D2, B an D3.
// Encoder 2 und die Drucktaster bleiben in diesem Test unbenutzt.
//
// RobustQuadrature::One zählt einen vollständigen Quadraturzyklus als
// einen Schritt. Das entspricht bei unserem bisherigen Messbild einer Rastung.

RobustQuadrature::One<2, 3> encoder;

int32_t lastPosition = 0;
uint32_t lastStatusMs = 0;

void setup() {
  Serial.begin(115200);

  // Die Bibliotheksversion 0.1.1 initialisiert im Base-Konstruktor
  // versehentlich stateA zweimal und lässt stateB uninitialisiert.
  // Deshalb beide internen Startzustände hier anhand der Pins korrigieren.
  noInterrupts();
  RobustQuadrature::stateA<2, 3> = digitalRead(2) ? 1 : -1;
  RobustQuadrature::stateB<2, 3> = digitalRead(3) ? 1 : -1;
  interrupts();

  if (!encoder.valid()) {
    Serial.println(F("FEHLER: D2/D3 sind fuer RobustQuadrature nicht interruptfaehig."));
    while (true) {
      delay(1000);
    }
  }

  lastPosition = encoder.position();

  Serial.println(F("Encoder 1 - Test mit RobustQuadrature 0.1.1"));
  Serial.println(F("A=D2, B=D3, COM=GND; interne Pull-ups aktiv"));
  Serial.println(F("Auswertung: 1 Schritt pro vollstaendigem Quadraturzyklus."));
  Serial.println(F("Encoder langsam, schnell und mit Richtungswechseln drehen."));
}

void loop() {
  const int32_t currentPosition = encoder.position();

  if (currentPosition != lastPosition) {
    const int32_t delta = currentPosition - lastPosition;

    Serial.print(F("["));
    Serial.print(millis());
    Serial.print(F(" ms] "));
    Serial.print(delta > 0 ? F("+") : F(""));
    Serial.print(delta);
    Serial.print(F(" | Position: "));
    Serial.println(currentPosition);

    lastPosition = currentPosition;
  }

  if (millis() - lastStatusMs >= 1000) {
    lastStatusMs = millis();
    Serial.print(F("STAT | Position: "));
    Serial.println(currentPosition);
  }
}

#include <Arduino.h>
#include <Servo.h>
#include <RobustQuadrature.h>

// Servo-Pruefantrieb fuer Encoder 1.
// Encoder: A=D2, B=D3, COM=GND.
// MG996R: Signal=D9, Versorgung ueber separates 5-6-V-Netzteil.
// Netzteil-GND und Arduino-GND muessen verbunden sein.
//
// Der Servo bewegt den Encoder zwischen zwei sicheren Zwischenpositionen.
// Die Auswertung zaehlt einen vollstaendigen Quadraturzyklus als einen Schritt
// (bei diesem Encoder voraussichtlich eine Rastung).

constexpr uint8_t SERVO_PIN = 9;
constexpr int SERVO_MIN_ANGLE = 50;
constexpr int SERVO_MAX_ANGLE = 130;
constexpr int SERVO_STEP_DEG = 5;
constexpr uint16_t SERVO_SETTLE_MS = 140;
constexpr uint16_t CYCLE_PAUSE_MS = 2000;

Servo testServo;
RobustQuadrature::One<2, 3> encoder;

int32_t cycleStartPosition = 0;

void printPosition(const __FlashStringHelper *label, int angle, int32_t previous) {
  const int32_t current = encoder.position();
  const int32_t delta = current - previous;

  Serial.print(label);
  Serial.print(F(" | Servo-Sollwinkel: "));
  Serial.print(angle);
  Serial.print(F(" Grad | Encoder-Delta: "));
  if (delta > 0) Serial.print('+');
  Serial.print(delta);
  Serial.print(F(" | Position: "));
  Serial.println(current);
}

void moveAndMeasure(int angle, const __FlashStringHelper *label) {
  const int32_t before = encoder.position();
  testServo.write(angle);
  delay(SERVO_SETTLE_MS);
  printPosition(label, angle, before);
}

void runSweep() {
  Serial.println();
  Serial.println(F("=== Hinweg ==="));
  const int32_t forwardStart = encoder.position();

  for (int angle = SERVO_MIN_ANGLE; angle <= SERVO_MAX_ANGLE; angle += SERVO_STEP_DEG) {
    moveAndMeasure(angle, F("HIN"));
  }

  const int32_t forwardEnd = encoder.position();
  Serial.print(F("HIN gesamt: "));
  Serial.println(forwardEnd - forwardStart);

  Serial.println(F("=== Rueckweg ==="));
  const int32_t reverseStart = encoder.position();

  for (int angle = SERVO_MAX_ANGLE; angle >= SERVO_MIN_ANGLE; angle -= SERVO_STEP_DEG) {
    moveAndMeasure(angle, F("RUECK"));
  }

  const int32_t reverseEnd = encoder.position();
  Serial.print(F("RUECK gesamt: "));
  Serial.println(reverseEnd - reverseStart);
  Serial.print(F("Bilanz Hin + Rueck: "));
  Serial.println(reverseEnd - forwardStart);
  Serial.println(F("Bei spielfreier Kopplung sollte die Bilanz nahe 0 liegen."));
}

void setup() {
  Serial.begin(115200);

  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);

  testServo.attach(SERVO_PIN);
  testServo.write(90);
  delay(1000);

  // Workaround fuer den Initialisierungsfehler in RobustQuadrature 0.1.1:
  // beide Startzustaende anhand der realen Pinpegel setzen.
  noInterrupts();
  RobustQuadrature::stateA<2, 3> = digitalRead(2) ? 1 : -1;
  RobustQuadrature::stateB<2, 3> = digitalRead(3) ? 1 : -1;
  interrupts();

  if (!encoder.valid()) {
    Serial.println(F("FEHLER: Encoderpins D2/D3 sind nicht interruptfaehig."));
    while (true) delay(1000);
  }

  cycleStartPosition = encoder.position();

  Serial.println(F("MG996R / Encoder-Pulstest"));
  Serial.println(F("Encoder: A=D2, B=D3, COM=GND; interne Pull-ups aktiv"));
  Serial.println(F("Servo: Signal=D9; externe 5-6-V-Versorgung, gemeinsame Masse!"));
  Serial.println(F("Servo-Sweep: 50 bis 130 Grad in 5-Grad-Schritten."));
  Serial.println(F("Haende vom Gestänge fernhalten. Servo vor dem Start mechanisch koppeln."));
}

void loop() {
  runSweep();
  delay(CYCLE_PAUSE_MS);
}

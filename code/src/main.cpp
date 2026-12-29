#include <Arduino.h>
#include <util/atomic.h>

// Breadboard-Test für zwei mechanische Inkrementalgeber.
// Arduino Nano / ATmega328P, beide Encoder an Port D.
constexpr uint8_t ENC1_A_BIT = PD2; // D2
constexpr uint8_t ENC1_B_BIT = PD3; // D3
constexpr uint8_t ENC2_A_BIT = PD5; // D5
constexpr uint8_t ENC2_B_BIT = PD6; // D6

struct EncoderState {
  volatile int32_t position;
  volatile int16_t pending;
  uint8_t previous;
};

EncoderState encoder1 = {0, 0, 0};
EncoderState encoder2 = {0, 0, 0};

// Quadratur-Übergangstabelle. Ein gültiger Zustandswechsel zählt
// einen einzelnen Flankenübergang; eine Rastung kann mehrere Schritte liefern.
const int8_t transitionTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

inline uint8_t readEncoderState(uint8_t aBit, uint8_t bBit, uint8_t portD) {
  return ((portD >> aBit) & 0x01) << 1 | ((portD >> bBit) & 0x01);
}

inline void updateEncoder(EncoderState &encoder, uint8_t current) {
  const uint8_t index = (encoder.previous << 2) | current;
  const int8_t change = transitionTable[index];

  if (change != 0) {
    encoder.position += change;
    encoder.pending += change;
  }

  encoder.previous = current;
}

ISR(PCINT2_vect) {
  const uint8_t portD = PIND;
  updateEncoder(encoder1, readEncoderState(ENC1_A_BIT, ENC1_B_BIT, portD));
  updateEncoder(encoder2, readEncoderState(ENC2_A_BIT, ENC2_B_BIT, portD));
}

void printEncoder(const char *name, EncoderState &encoder) {
  int16_t movement;
  int32_t position;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    movement = encoder.pending;
    encoder.pending = 0;
    position = encoder.position;
  }

  if (movement == 0) {
    return;
  }

  Serial.print(name);
  Serial.print(F(": "));
  Serial.print(movement > 0 ? F("Rechts") : F("Links"));
  Serial.print(F(" | Schritte: "));
  Serial.print(movement);
  Serial.print(F(" | Position: "));
  Serial.println(position);
}

void setup() {
  Serial.begin(115200);

  // Interne Pull-ups: Encoder-COM an GND, A/B an die Eingänge.
  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(5, INPUT_PULLUP);
  pinMode(6, INPUT_PULLUP);

  const uint8_t portD = PIND;
  encoder1.previous = readEncoderState(ENC1_A_BIT, ENC1_B_BIT, portD);
  encoder2.previous = readEncoderState(ENC2_A_BIT, ENC2_B_BIT, portD);

  // Pin-Change-Interrupts für D2, D3, D5 und D6 (PCINT18, 19, 21, 22).
  PCICR |= _BV(PCIE2);
  PCMSK2 |= _BV(PCINT18) | _BV(PCINT19) | _BV(PCINT21) | _BV(PCINT22);

  Serial.println(F("Estlcam Remote - Encoder-Breadboardtest"));
  Serial.println(F("Encoder 1: A=D2, B=D3 | Encoder 2: A=D5, B=D6"));
  Serial.println(F("COM jeweils an GND; Taster werden noch nicht ausgewertet."));
}

void loop() {
  printEncoder("Encoder 1", encoder1);
  printEncoder("Encoder 2", encoder2);
}

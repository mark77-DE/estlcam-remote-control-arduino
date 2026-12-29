#include <Arduino.h>
#include <util/atomic.h>

// Diagnosetest für Encoder 1 am Arduino Nano / ATmega328P.
// Encoder-COM an GND, A an D2, B an D3.
// Encoder 2 und die Drucktaster bleiben in diesem Test unbenutzt.

constexpr uint8_t ENC_A_BIT = PD2; // D2 / PCINT18
constexpr uint8_t ENC_B_BIT = PD3; // D3 / PCINT19
constexpr uint8_t EVENT_QUEUE_SIZE = 32;
constexpr uint32_t DEBOUNCE_US = 2000; // Zustand muss 2 ms stabil bleiben

struct EncoderEvent {
  uint8_t from;
  uint8_t to;
  int8_t delta;
  uint32_t timestampMs;
};

volatile EncoderEvent eventQueue[EVENT_QUEUE_SIZE];
volatile uint8_t queueHead = 0;
volatile uint8_t queueTail = 0;
volatile uint8_t rawState = 0;
volatile uint32_t rawChangedAtUs = 0;
volatile uint16_t validTransitions = 0;
volatile uint16_t invalidTransitions = 0;
volatile uint16_t droppedEvents = 0;

uint8_t stableState = 0;
int32_t position = 0;

// Quadratur-Decoder: ein gültiger Übergang = ein Schritt.
// Ungültige Zustandswechsel (beide Bits gleichzeitig) werden separat gezählt.
const int8_t transitionTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

inline uint8_t readEncoderState(uint8_t portD) {
  return (((portD >> ENC_A_BIT) & 1U) << 1) |
         ((portD >> ENC_B_BIT) & 1U);
}

// Der Interrupt merkt sich nur den zuletzt beobachteten Rohzustand.
// Die Auswertung erfolgt später, wenn dieser Zustand lange genug stabil war.
ISR(PCINT2_vect) {
  const uint8_t currentState = readEncoderState(PIND);
  if (currentState != rawState) {
    rawState = currentState;
    rawChangedAtUs = micros();
  }
}

void queueEvent(uint8_t from, uint8_t to, int8_t delta) {
  const uint8_t nextHead = (queueHead + 1) % EVENT_QUEUE_SIZE;
  if (nextHead == queueTail) {
    ++droppedEvents;
    return;
  }

  eventQueue[queueHead].from = from;
  eventQueue[queueHead].to = to;
  eventQueue[queueHead].delta = delta;
  eventQueue[queueHead].timestampMs = millis();
  queueHead = nextHead;
}

void processStableEncoderState() {
  uint8_t candidateState;
  uint32_t changedAtUs;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    candidateState = rawState;
    changedAtUs = rawChangedAtUs;
  }

  if (candidateState == stableState) {
    return;
  }

  if ((uint32_t)(micros() - changedAtUs) < DEBOUNCE_US) {
    return;
  }

  const uint8_t from = stableState;
  const uint8_t index = (from << 2) | candidateState;
  const int8_t delta = transitionTable[index];

  if (delta == 0) {
    ++invalidTransitions;
  } else {
    ++validTransitions;
    position += delta;
  }

  queueEvent(from, candidateState, delta);
  stableState = candidateState;
}

void printQueuedEvents() {
  while (true) {
    EncoderEvent event;
    bool available = false;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      if (queueTail != queueHead) {
        event.from = eventQueue[queueTail].from;
        event.to = eventQueue[queueTail].to;
        event.delta = eventQueue[queueTail].delta;
        event.timestampMs = eventQueue[queueTail].timestampMs;
        queueTail = (queueTail + 1) % EVENT_QUEUE_SIZE;
        available = true;
      }
    }

    if (!available) {
      break;
    }

    Serial.print(F("["));
    Serial.print(event.timestampMs);
    Serial.print(F(" ms] A/B "));
    Serial.print((event.from >> 1) & 1);
    Serial.print((event.from) & 1);
    Serial.print(F(" -> "));
    Serial.print((event.to >> 1) & 1);
    Serial.print((event.to) & 1);

    if (event.delta > 0) {
      Serial.print(F(" | gueltig +1"));
    } else if (event.delta < 0) {
      Serial.print(F(" | gueltig -1"));
    } else {
      Serial.print(F(" | UNGUELTIG (beide Bits gewechselt)"));
    }

    Serial.println();
  }
}

void printStatistics() {
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint < 1000) {
    return;
  }
  lastPrint = millis();

  uint16_t valid;
  uint16_t invalid;
  uint16_t dropped;
  int32_t currentPosition;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    valid = validTransitions;
    invalid = invalidTransitions;
    dropped = droppedEvents;
    currentPosition = position;
  }

  Serial.print(F("STAT | gueltige Uebergaenge: "));
  Serial.print(valid);
  Serial.print(F(" | ungueltige: "));
  Serial.print(invalid);
  Serial.print(F(" | Position: "));
  Serial.print(currentPosition);
  Serial.print(F(" | verlorene Logzeilen: "));
  Serial.println(dropped);
}

void setup() {
  Serial.begin(115200);

  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);

  stableState = readEncoderState(PIND);
  rawState = stableState;
  rawChangedAtUs = micros();

  // Pin-Change-Interrupts für D2 und D3.
  PCICR |= _BV(PCIE2);
  PCMSK2 |= _BV(PCINT18) | _BV(PCINT19);

  Serial.println(F("Encoder 1 - Rastungs-/Prelltest mit Entprellung"));
  Serial.println(F("A=D2, B=D3, COM=GND; interne Pull-ups aktiv"));
  Serial.println(F("Entprellzeit: 2000 us (2 ms)"));
  Serial.println(F("Encoder langsam drehen und beide Richtungen testen."));
}

void loop() {
  processStableEncoderState();
  printQueuedEvents();
  printStatistics();
}

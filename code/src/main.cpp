#include <Arduino.h>
#include <Wire.h>
#include <util/atomic.h>

// Estlcam Mini-DIN handwheel interface.
// Arduino Nano / ATmega328P
//
// I2C: address 0x02, 10 kHz, SDA=A4, SCL=A5.
// Mini-DIN signals: GND, SDA, +5V, encoder A, SCL, encoder B.
// The large handwheel encoder is connected directly to the Estlcam adapter.
//
// Local controls:
// Feed override:   encoder A=D2, B=D3
// Spindle override: encoder A=D4, B=D5
// OK button: D8, switch to GND (internal pull-up)

namespace {
constexpr uint8_t I2C_ADDRESS = 0x02;
constexpr uint32_t I2C_CLOCK_HZ = 10000;
constexpr uint8_t REQUEST_SIZE = 9;
constexpr uint8_t RESPONSE_SIZE = 15;

constexpr uint8_t FEED_ENCODER_A_PIN = 2;
constexpr uint8_t FEED_ENCODER_B_PIN = 3;
constexpr uint8_t SPINDLE_ENCODER_A_PIN = 4;
constexpr uint8_t SPINDLE_ENCODER_B_PIN = 5;
constexpr uint8_t OK_BUTTON_PIN = 8;

constexpr uint16_t OVERRIDE_START_VALUE = 32768;
constexpr uint16_t OVERRIDE_STEP = 256;
constexpr uint8_t BUTTON_DEBOUNCE_MS = 25;

constexpr uint8_t MODE_IDLE = 0;
constexpr uint8_t MODE_DATA = 1;
constexpr uint8_t MODE_STATUS = 2;
constexpr uint8_t MODE_IDENTIFY = 3;
constexpr uint8_t MODE_CHALLENGE = 4;
constexpr uint8_t MODE_SERIAL = 5;

constexpr uint8_t CHALLENGE[12] = {
    0x3B, 0x59, 0xE8, 0x2A, 0xE9, 0xB1,
    0xBE, 0xD8, 0x00, 0x00, 0x00, 0x00
};
constexpr char IDENTIFICATION[] = "Handrad 0001";
constexpr char SERIAL_NUMBER[] = "NANO00000001";

volatile uint8_t activeMode = MODE_IDLE;
volatile uint16_t feedOverride = OVERRIDE_START_VALUE;
volatile uint16_t spindleOverride = OVERRIDE_START_VALUE;
volatile bool okButtonPressed = false;

uint8_t response[RESPONSE_SIZE] = {};
uint8_t frameCounter = 0;

struct EncoderState {
  uint8_t pinA;
  uint8_t pinB;
  uint8_t lastState;
  int8_t transitionCount;
  volatile uint16_t *value;
  const char *label;
};

EncoderState feedEncoder = {
    FEED_ENCODER_A_PIN, FEED_ENCODER_B_PIN, 0, 0, &feedOverride, "Feed"
};
EncoderState spindleEncoder = {
    SPINDLE_ENCODER_A_PIN, SPINDLE_ENCODER_B_PIN, 0, 0, &spindleOverride, "Spindle"
};

// Full quadrature transition table. One detent is four valid transitions.
constexpr int8_t QUADRATURE_TABLE[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

uint8_t lastRawButtonState = HIGH;
uint8_t stableButtonState = HIGH;
uint32_t buttonChangeTime = 0;

uint8_t readEncoderState(const EncoderState &encoder) {
  const uint8_t a = digitalRead(encoder.pinA) == HIGH ? 1 : 0;
  const uint8_t b = digitalRead(encoder.pinB) == HIGH ? 1 : 0;
  return static_cast<uint8_t>((a << 1) | b);
}

uint8_t calculateChecksum(const uint8_t *data) {
  uint8_t checksum = 0;
  for (uint8_t i = 0; i < 14; ++i) {
    checksum ^= data[i];
    ++checksum;
  }
  return checksum;
}

void receiveEvent(int byteCount) {
  uint8_t received[REQUEST_SIZE];
  uint8_t count = 0;

  while (Wire.available()) {
    const uint8_t value = static_cast<uint8_t>(Wire.read());
    if (count < REQUEST_SIZE) {
      received[count] = value;
    }
    ++count;
  }

  if (byteCount == REQUEST_SIZE && count == REQUEST_SIZE) {
    activeMode = received[0];
  }
}

void writeWord(uint8_t lowByteIndex, uint16_t value) {
  response[lowByteIndex] = static_cast<uint8_t>(value & 0xFF);
  response[lowByteIndex + 1] = static_cast<uint8_t>(value >> 8);
}

bool prepareResponse() {
  const uint8_t mode = activeMode;

  for (uint8_t i = 0; i < 12; ++i) {
    response[i] = 0;
  }

  switch (mode) {
    case MODE_DATA:
    case MODE_STATUS:
      response[0] = 0xFF;

      // Button bits 0, 1, 2 and 4-7 remain high.
      // Bit 3 is low while the physical OK button is pressed.
      response[1] = okButtonPressed ? 0xF7 : 0xFF;

      writeWord(2, feedOverride);
      writeWord(4, spindleOverride);

      // X, Y and Z joystick axes are centered until the joystick is added.
      writeWord(6, 32768);
      writeWord(8, 32768);
      writeWord(10, 32768);
      break;

    case MODE_IDENTIFY:
      for (uint8_t i = 0; i < 12; ++i) {
        response[i] = static_cast<uint8_t>(IDENTIFICATION[i]);
      }
      break;

    case MODE_CHALLENGE:
      for (uint8_t i = 0; i < 12; ++i) {
        response[i] = CHALLENGE[i];
      }
      break;

    case MODE_SERIAL:
      for (uint8_t i = 0; i < 12; ++i) {
        response[i] = static_cast<uint8_t>(SERIAL_NUMBER[i]);
      }
      break;

    default:
      return false;
  }

  response[12] = mode;
  response[13] = ++frameCounter;
  response[14] = calculateChecksum(response);
  return true;
}

void requestEvent() {
  if (activeMode == MODE_IDLE) {
    return;
  }

  if (prepareResponse()) {
    Wire.write(response, RESPONSE_SIZE);
  }
}

void printOverride(const EncoderState &encoder) {
  uint16_t currentValue;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    currentValue = *encoder.value;
  }

  Serial.print(encoder.label);
  Serial.print(F(" | Wert: "));
  Serial.print(currentValue);
  Serial.print(F(" | "));
  Serial.print((static_cast<uint32_t>(currentValue) * 100UL) / 65535UL);
  Serial.println(F(" %"));
}

void applyEncoderDetent(EncoderState &encoder, int8_t direction) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    uint16_t value = *encoder.value;

    if (direction > 0) {
      value = (value > (65535U - OVERRIDE_STEP))
          ? 65535U
          : static_cast<uint16_t>(value + OVERRIDE_STEP);
    } else {
      value = (value < OVERRIDE_STEP)
          ? 0U
          : static_cast<uint16_t>(value - OVERRIDE_STEP);
    }

    *encoder.value = value;
  }

  printOverride(encoder);
}

void updateEncoder(EncoderState &encoder) {
  const uint8_t currentState = readEncoderState(encoder);
  const uint8_t tableIndex = static_cast<uint8_t>(
      (encoder.lastState << 2) | currentState
  );

  encoder.transitionCount += QUADRATURE_TABLE[tableIndex];
  encoder.lastState = currentState;

  if (encoder.transitionCount >= 4) {
    encoder.transitionCount -= 4;
    applyEncoderDetent(encoder, 1);
  } else if (encoder.transitionCount <= -4) {
    encoder.transitionCount += 4;
    applyEncoderDetent(encoder, -1);
  }
}

void updateOkButton() {
  const uint8_t rawState = digitalRead(OK_BUTTON_PIN);

  if (rawState != lastRawButtonState) {
    lastRawButtonState = rawState;
    buttonChangeTime = millis();
  }

  if ((millis() - buttonChangeTime) >= BUTTON_DEBOUNCE_MS &&
      rawState != stableButtonState) {
    stableButtonState = rawState;
    okButtonPressed = (stableButtonState == LOW);
    Serial.println(okButtonPressed ? F("OK | gedrueckt") : F("OK | losgelassen"));
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);

  pinMode(FEED_ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(FEED_ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(SPINDLE_ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(SPINDLE_ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(OK_BUTTON_PIN, INPUT_PULLUP);

  feedEncoder.lastState = readEncoderState(feedEncoder);
  spindleEncoder.lastState = readEncoderState(spindleEncoder);
  lastRawButtonState = digitalRead(OK_BUTTON_PIN);
  stableButtonState = lastRawButtonState;
  buttonChangeTime = millis();

  Wire.begin(I2C_ADDRESS);
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);

  Serial.println(F("Estlcam Remote | Encoder-Test bereit"));
  Serial.println(F("Feed: D2/D3 | Spindle: D4/D5 | OK: D8 gegen GND"));
  Serial.println(F("Startwerte: Feed 50 %, Spindle 50 %"));
}

void loop() {
  updateEncoder(feedEncoder);
  updateEncoder(spindleEncoder);
  updateOkButton();
}

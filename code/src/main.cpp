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
// Program start/stop: D6, spindle on/off: D7, OK: D8; all switch to GND.
// 3-axis analog joystick: X=A0, Y=A1, Z=A2; powered from 5V/GND.
// LINK LED: D9 through 330 ohm to GND; flashes on Estlcam I2C requests.
// 5V LED: connect directly between 5V and GND through a 330 ohm resistor.

namespace {
constexpr uint8_t I2C_ADDRESS = 0x02;
constexpr uint32_t I2C_CLOCK_HZ = 10000;
constexpr uint8_t REQUEST_SIZE = 9;
constexpr uint8_t RESPONSE_SIZE = 15;

constexpr uint8_t FEED_ENCODER_A_PIN = 2;
constexpr uint8_t FEED_ENCODER_B_PIN = 3;
constexpr uint8_t SPINDLE_ENCODER_A_PIN = 4;
constexpr uint8_t SPINDLE_ENCODER_B_PIN = 5;
constexpr uint8_t PROGRAM_BUTTON_PIN = 6;
constexpr uint8_t SPINDLE_BUTTON_PIN = 7;
constexpr uint8_t OK_BUTTON_PIN = 8;
constexpr uint8_t LINK_LED_PIN = 9;
constexpr uint16_t LINK_LED_PULSE_MS = 80;
constexpr uint8_t JOYSTICK_X_PIN = A0;
constexpr uint8_t JOYSTICK_Y_PIN = A1;
constexpr uint8_t JOYSTICK_Z_PIN = A2;

constexpr uint16_t OVERRIDE_START_VALUE = 32768;
constexpr uint16_t JOYSTICK_OUTPUT_CENTER = 32768;
constexpr uint16_t JOYSTICK_DEADZONE = 25;
constexpr uint8_t JOYSTICK_CALIBRATION_SAMPLES = 32;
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
volatile bool programButtonPressed = false;
volatile bool spindleButtonPressed = false;
volatile bool okButtonPressed = false;
volatile uint16_t joystickX = JOYSTICK_OUTPUT_CENTER;
volatile uint16_t joystickY = JOYSTICK_OUTPUT_CENTER;
volatile uint16_t joystickZ = JOYSTICK_OUTPUT_CENTER;

uint16_t joystickCenterX = 512;
uint16_t joystickCenterY = 512;
uint16_t joystickCenterZ = 512;
uint32_t lastJoystickDebugTime = 0;

uint8_t response[RESPONSE_SIZE] = {};
uint8_t frameCounter = 0;
volatile bool linkActivityPending = false;
uint32_t linkLedOnTime = 0;
bool linkLedIsOn = false;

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

struct ButtonState {
  uint8_t pin;
  uint8_t lastRawState;
  uint8_t stableState;
  uint32_t changeTime;
  volatile bool *pressed;
  const char *label;
};

ButtonState programButton = {
    PROGRAM_BUTTON_PIN, HIGH, HIGH, 0, &programButtonPressed, "Programm"
};
ButtonState spindleButton = {
    SPINDLE_BUTTON_PIN, HIGH, HIGH, 0, &spindleButtonPressed, "Spindel"
};
ButtonState okButton = {
    OK_BUTTON_PIN, HIGH, HIGH, 0, &okButtonPressed, "OK"
};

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

uint16_t calibrateJoystickCenter(uint8_t pin) {
  uint32_t total = 0;
  for (uint8_t i = 0; i < JOYSTICK_CALIBRATION_SAMPLES; ++i) {
    total += analogRead(pin);
    delay(2);
  }
  return static_cast<uint16_t>(total / JOYSTICK_CALIBRATION_SAMPLES);
}

uint16_t mapJoystickAxis(uint16_t raw, uint16_t center) {
  if (raw + JOYSTICK_DEADZONE >= center &&
      raw <= center + JOYSTICK_DEADZONE) {
    return JOYSTICK_OUTPUT_CENTER;
  }

  if (raw > center) {
    const uint16_t usableRange = static_cast<uint16_t>(1023U - center);
    const uint16_t adjusted = raw - center - JOYSTICK_DEADZONE;
    const uint16_t range = (usableRange > JOYSTICK_DEADZONE)
        ? static_cast<uint16_t>(usableRange - JOYSTICK_DEADZONE)
        : 1U;
    const uint32_t scaled = static_cast<uint32_t>(adjusted) * 32767UL / range;
    return static_cast<uint16_t>(JOYSTICK_OUTPUT_CENTER +
        (scaled > 32767UL ? 32767UL : scaled));
  }

  const uint16_t usableRange = center;
  const uint16_t adjusted = center - raw - JOYSTICK_DEADZONE;
  const uint16_t range = (usableRange > JOYSTICK_DEADZONE)
      ? static_cast<uint16_t>(usableRange - JOYSTICK_DEADZONE)
      : 1U;
  const uint32_t scaled = static_cast<uint32_t>(adjusted) * 32768UL / range;
  return static_cast<uint16_t>(JOYSTICK_OUTPUT_CENTER -
      (scaled > 32768UL ? 32768UL : scaled));
}

void updateJoystick() {
  const uint16_t rawX = analogRead(JOYSTICK_X_PIN);
  const uint16_t rawY = analogRead(JOYSTICK_Y_PIN);
  const uint16_t rawZ = analogRead(JOYSTICK_Z_PIN);

  const uint16_t x = mapJoystickAxis(rawX, joystickCenterX);
  const uint16_t y = mapJoystickAxis(rawY, joystickCenterY);
  const uint16_t z = mapJoystickAxis(rawZ, joystickCenterZ);

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    joystickX = x;
    joystickY = y;
    joystickZ = z;
  }

  // Throttled diagnostics: keep serial output out of the I2C callbacks.
  if (millis() - lastJoystickDebugTime >= 250) {
    lastJoystickDebugTime = millis();
    Serial.print(F("JOY raw X/Y/Z: "));
    Serial.print(rawX);
    Serial.print('/');
    Serial.print(rawY);
    Serial.print('/');
    Serial.print(rawZ);
    Serial.print(F(" | Estlcam: "));
    Serial.print(x);
    Serial.print('/');
    Serial.print(y);
    Serial.print('/');
    Serial.println(z);
  }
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
      // Active-low button bits: bit 0 = program, bit 1 = spindle, bit 3 = OK.
      response[1] = 0xFF;
      if (programButtonPressed) response[1] &= static_cast<uint8_t>(~(1U << 0));
      if (spindleButtonPressed) response[1] &= static_cast<uint8_t>(~(1U << 1));
      if (okButtonPressed) response[1] &= static_cast<uint8_t>(~(1U << 3));

      writeWord(2, feedOverride);
      writeWord(4, spindleOverride);

      writeWord(6, joystickX);
      writeWord(8, joystickY);
      writeWord(10, joystickZ);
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
  // Mark activity in the I2C callback; the visible LED pulse is handled in loop().
  linkActivityPending = true;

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

void updateLinkLed() {
  bool activity = false;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    activity = linkActivityPending;
    linkActivityPending = false;
  }

  const uint32_t now = millis();
  if (activity) {
    linkLedIsOn = true;
    linkLedOnTime = now;
    digitalWrite(LINK_LED_PIN, HIGH);
  } else if (linkLedIsOn && (now - linkLedOnTime >= LINK_LED_PULSE_MS)) {
    linkLedIsOn = false;
    digitalWrite(LINK_LED_PIN, LOW);
  }
}

void updateButton(ButtonState &button) {
  const uint8_t rawState = digitalRead(button.pin);

  if (rawState != button.lastRawState) {
    button.lastRawState = rawState;
    button.changeTime = millis();
  }

  if ((millis() - button.changeTime) >= BUTTON_DEBOUNCE_MS &&
      rawState != button.stableState) {
    button.stableState = rawState;
    const bool pressed = (button.stableState == LOW);
    *(button.pressed) = pressed;

    Serial.print(button.label);
    Serial.println(pressed ? F(" | gedrueckt") : F(" | losgelassen"));
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);

  pinMode(FEED_ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(FEED_ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(SPINDLE_ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(SPINDLE_ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(PROGRAM_BUTTON_PIN, INPUT_PULLUP);
  pinMode(SPINDLE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(OK_BUTTON_PIN, INPUT_PULLUP);
  pinMode(LINK_LED_PIN, OUTPUT);
  digitalWrite(LINK_LED_PIN, LOW);

  Serial.println(F("Joystick bitte in Mittelstellung halten..."));
  joystickCenterX = calibrateJoystickCenter(JOYSTICK_X_PIN);
  joystickCenterY = calibrateJoystickCenter(JOYSTICK_Y_PIN);
  joystickCenterZ = calibrateJoystickCenter(JOYSTICK_Z_PIN);

  feedEncoder.lastState = readEncoderState(feedEncoder);
  spindleEncoder.lastState = readEncoderState(spindleEncoder);
  programButton.lastRawState = programButton.stableState = digitalRead(PROGRAM_BUTTON_PIN);
  spindleButton.lastRawState = spindleButton.stableState = digitalRead(SPINDLE_BUTTON_PIN);
  okButton.lastRawState = okButton.stableState = digitalRead(OK_BUTTON_PIN);
  programButton.changeTime = spindleButton.changeTime = okButton.changeTime = millis();

  Wire.begin(I2C_ADDRESS);
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);

  Serial.println(F("Estlcam Remote | Encoder-Test bereit"));
  Serial.println(F("Feed-Encoder: D2/D3 | Spindle-Encoder: D4/D5"));
  Serial.println(F("Programm: D6 | Spindel: D7 | OK: D8 (jeweils gegen GND)"));
  Serial.println(F("Joystick: X=A0 | Y=A1 | Z=A2"));
  Serial.println(F("LINK-LED: D9 | 5V-LED: direkt an 5V/GND mit Vorwiderstand"));
  Serial.print(F("Joystick-Mitte: X="));
  Serial.print(joystickCenterX);
  Serial.print(F(" Y="));
  Serial.print(joystickCenterY);
  Serial.print(F(" Z="));
  Serial.println(joystickCenterZ);
  Serial.println(F("Startwerte: Feed 50 %, Spindle 50 %"));
}

void loop() {
  updateEncoder(feedEncoder);
  updateEncoder(spindleEncoder);
  updateButton(programButton);
  updateButton(spindleButton);
  updateButton(okButton);
  updateLinkLed();
  updateJoystick();
}

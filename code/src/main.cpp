#include <Arduino.h>
#include <Wire.h>

// Estlcam Mini-DIN handwheel interface.
// Arduino Nano / ATmega328P
//
// I2C: address 0x02, 10 kHz, SDA=A4, SCL=A5.
// Mini-DIN signals: GND, SDA, +5V, encoder A, SCL, encoder B.
//
// This first firmware stage implements the Estlcam protocol handshake.
// The handwheel encoder is connected directly to the Estlcam adapter;
// it is not transmitted in the I2C data frame.

namespace {
constexpr uint8_t I2C_ADDRESS = 0x02;
constexpr uint32_t I2C_CLOCK_HZ = 10000;
constexpr uint8_t REQUEST_SIZE = 9;
constexpr uint8_t RESPONSE_SIZE = 15;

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
constexpr char IDENTIFICATION[12] = "Handrad 0001";
constexpr char SERIAL_NUMBER[12] = "NANO00000001";

volatile uint8_t activeMode = MODE_IDLE;
volatile uint8_t requestData[REQUEST_SIZE] = {};
uint8_t response[RESPONSE_SIZE] = {};
uint8_t frameCounter = 0;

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
    for (uint8_t i = 0; i < REQUEST_SIZE; ++i) {
      requestData[i] = received[i];
    }
    activeMode = received[0];
  }
}

void prepareResponse() {
  const uint8_t mode = activeMode;

  // Default data frame: released buttons, centered joystick and neutral
  // override values. Physical controls are added in the next development step.
  for (uint8_t i = 0; i < 12; ++i) {
    response[i] = 0;
  }

  switch (mode) {
    case MODE_DATA:
    case MODE_STATUS:
      response[0] = 0xFF;
      response[1] = 0xFF;
      // Feed override (bytes 3-4) and spindle override (bytes 5-6).
      response[2] = 0x00;
      response[3] = 0x80;
      response[4] = 0x00;
      response[5] = 0x80;
      // X, Y and Z joystick axes centered at 50%.
      response[6] = 0x00;
      response[7] = 0x80;
      response[8] = 0x00;
      response[9] = 0x80;
      response[10] = 0x00;
      response[11] = 0x80;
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
      return;
  }

  response[12] = mode;
  response[13] = ++frameCounter;
  response[14] = calculateChecksum(response);
}

void requestEvent() {
  if (activeMode == MODE_IDLE) {
    return;
  }

  prepareResponse();
  if (activeMode != MODE_IDLE) {
    Wire.write(response, RESPONSE_SIZE);
  }
}
}  // namespace

void setup() {
  Wire.begin(I2C_ADDRESS);
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
}

void loop() {
  // Protocol callbacks handle the Estlcam request/response cycle.
  // Sensor acquisition and control mapping are intentionally not part
  // of this handshake-only firmware stage.
}

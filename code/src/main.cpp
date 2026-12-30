#include <Arduino.h>
#include <Wire.h>

// Estlcam Mini-DIN handwheel interface.
// Arduino Nano / ATmega328P
//
// I2C: address 0x02, 10 kHz, SDA=A4, SCL=A5.
// Mini-DIN signals: GND, SDA, +5V, encoder A, SCL, encoder B.
// The handwheel encoder is connected directly to the Estlcam adapter.

// Temporary protocol test:
// - OK button is temporarily simulated: toggles every 2 seconds.
// - Feed and spindle overrides sweep between 0 and 65535.
// Remove the simulated override values after confirming the Estlcam display.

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
constexpr char IDENTIFICATION[] = "Handrad 0001";
constexpr char SERIAL_NUMBER[] = "NANO00000001";

volatile uint8_t activeMode = MODE_IDLE;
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
    activeMode = received[0];
  }
}

// Triangle wave from 0 to 65535 and back, with a 12.8-second period.
uint16_t simulatedPotValue(uint32_t timeOffsetMs) {
  const uint32_t phase = (millis() + timeOffsetMs) % 12800UL;
  const uint32_t halfPeriod = 6400UL;
  const uint32_t value = (phase <= halfPeriod)
      ? (phase * 65535UL) / halfPeriod
      : ((12800UL - phase) * 65535UL) / halfPeriod;
  return static_cast<uint16_t>(value);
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
    case MODE_STATUS: {
      response[0] = 0xFF;

      // Temporary OK test: alternate pressed/released every 2 seconds.
      // Pressed clears bit 3; released leaves all button bits high.
      response[1] = ((millis() / 2000UL) % 2UL) == 0UL ? 0xF7 : 0xFF;

      // Temporary simulated feed and spindle override values.
      // The spindle value runs half a cycle out of phase with feed.
      writeWord(2, simulatedPotValue(0));
      writeWord(4, simulatedPotValue(6400));

      // X, Y and Z joystick axes centered at 50%.
      writeWord(6, 32768);
      writeWord(8, 32768);
      writeWord(10, 32768);
      break;
    }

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
}  // namespace

void setup() {
  Wire.begin(I2C_ADDRESS);
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
}

void loop() {
  // Protocol callbacks handle the Estlcam request/response cycle.
}

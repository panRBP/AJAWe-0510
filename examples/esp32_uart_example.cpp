/*
 * Minimal Arduino-ESP32 example for the AJAWe-0510 protocol.
 *
 * This file deliberately does not choose ESP32-C3 GPIO numbers. Initialize
 * the HardwareSerial instance using the RX/TX pins that are actually wired
 * on your ESP32-C3 board. Connect ESP TX -> ATmega PD0/RXD and ESP RX <-
 * ATmega PD1/TXD, and share GND.
 */
#include <Arduino.h>
#include <stdint.h>

namespace Ajawe0510 {

static constexpr uint8_t kSync1 = 0xAA;
static constexpr uint8_t kSync2 = 0x55;
static constexpr uint8_t kDisplayCommand = 0x01;
static constexpr uint8_t kButtonCommand = 0x10;
static constexpr uint8_t kPayloadLength = 40;

/* frame[row][matrix]: row 0 is W1/top; matrix 0 is leftmost.
 * In each logical byte bit 0 is K1 and bit 7 is K8. */
void sendDisplayFrame(HardwareSerial &uart, const uint8_t frame[8][5])
{
    uint8_t checksum = (uint8_t)(kDisplayCommand ^ kPayloadLength);

    uart.write(kSync1);
    uart.write(kSync2);
    uart.write(kDisplayCommand);
    uart.write(kPayloadLength);

    for (uint8_t row = 0; row < 8; ++row) {
        for (uint8_t matrix = 0; matrix < 5; ++matrix) {
            uint8_t pixelByte = frame[row][matrix];
            uart.write(pixelByte);
            checksum ^= pixelByte;
        }
    }
    uart.write(checksum);
}

/* Returns one debounced SW2/SW4 press per call. Call repeatedly from loop(). */
bool pollButtonPress(HardwareSerial &uart, uint8_t &buttonId)
{
    static uint8_t state = 0;
    static uint8_t checksum = 0;
    static uint8_t receivedButton = 0;
    static uint8_t receivedEvent = 0;

    while (uart.available() > 0) {
        const uint8_t value = (uint8_t)uart.read();
        switch (state) {
        case 0: // SYNC1
            if (value == kSync1) state = 1;
            break;
        case 1: // SYNC2
            if (value == kSync2) state = 2;
            else state = (value == kSync1) ? 1 : 0;
            break;
        case 2: // CMD
            if (value == kButtonCommand) {
                checksum = value;
                state = 3;
            } else state = (value == kSync1) ? 1 : 0;
            break;
        case 3: // LEN
            if (value == 2) {
                checksum ^= value;
                state = 4;
            } else state = (value == kSync1) ? 1 : 0;
            break;
        case 4: // button_id
            receivedButton = value;
            checksum ^= value;
            state = 5;
            break;
        case 5: // event
            receivedEvent = value;
            checksum ^= value;
            state = 6;
            break;
        default: // XOR
            state = (value == kSync1) ? 1 : 0;
            if (value == checksum && receivedEvent == 1 &&
                (receivedButton == 2 || receivedButton == 4)) {
                buttonId = receivedButton;
                return true;
            }
            break;
        }
    }
    return false;
}

/* Example calls from the application's setup()/loop():
 *
 *   HardwareSerial &link = Serial1; // initialize with your wired GPIO pins
 *   uint8_t testFrame[8][5] = {};
 *   testFrame[0][0] = 0x01;         // one pixel: W1, left matrix, K1
 *   sendDisplayFrame(link, testFrame);
 *
 *   uint8_t button;
 *   if (pollButtonPress(link, button)) {
 *       // button is 2 (SW2) or 4 (SW4)
 *   }
 */

} // namespace Ajawe0510

# UART protocol example — AJAWe-0510

UART is **8N1**, with no flow control. The ATmega8 runs at 8 MHz:

| Setting | Baud | ATmega UBRR | U2X |
|---|---:|---:|---:|
| Default / `BAUD L` | 62 500 | 7 | 0 |
| `BAUD H` | 125 000 | 3 | 0 |

The ESP32-C3 UART TX must connect to ATmega PD0/RXD, and ESP32-C3 UART RX to ATmega PD1/TXD, with a shared GND and compatible logic levels. ESP32-C3 GPIO numbers are intentionally not specified here because they depend on the actual wiring.

## ESP32-C3 → ATmega8: display frame (`CMD 0x01`)

```text
[0xAA] [0x55] [0x01] [0x28] [40 payload bytes] [XOR]
```

Payload is `frame[8][5]`, row-major:

```text
W1/M0, W1/M1, ... W1/M4, W2/M0, ... W8/M4
```

`M0` is the leftmost matrix and `M4` is the rightmost. In each payload byte, bit 0 is K1 and bit 7 is K8; logical `1` means LED on. The ATmega applies the board-specific remap and the physical active-LOW inversion.

Checksum:

```text
XOR = 0x01 ^ 0x28 ^ payload[0] ^ payload[1] ^ ... ^ payload[39]
```

### Display examples

All pixels off (checksum is `0x01 ^ 0x28 = 0x29`):

```text
AA 55 01 28 00 00 00 ... 00 29
                  └── 40 payload bytes ──┘
```

Only W1, M0, K1 on (`payload[0]=0x01`, remaining 39 bytes zero; checksum `0x28`):

```text
AA 55 01 28 01 00 00 ... 00 28
                  └── 40 payload bytes ──┘
```

## ATmega8 → ESP32-C3: button press (`CMD 0x10`)

```text
[0xAA] [0x55] [0x10] [0x02] [button_id] [event] [XOR]
```

- `button_id=2`: SW2.
- `button_id=4`: SW4.
- `event=0x01`: debounced press.
- No release, repeat, long-press or ACK frames are sent.
- Events are sent only in normal display mode, not in SETUP.

Checksum is `0x10 ^ 0x02 ^ button_id ^ event`.

Examples:

```text
AA 55 10 02 02 01 11    # SW2 press
AA 55 10 02 04 01 17    # SW4 press
```

There is no status/notify command in the current minimal protocol. The ESP32-C3 sends display frames; the ATmega sends only button events.

## Timing and display behavior

- The current frame timeout is 5 seconds without a valid display frame; then the ATmega shows its animated control fill.
- Frames with an invalid XOR are discarded; the last valid display is retained until timeout.
- Frames received during SETUP are ignored for display.
- SETUP BAUD value is stored in ATmega EEPROM; changing it does not change UART speed live. Configure the ESP32-C3 to the same baud and restart both devices.
- A typical 15 Hz sender can send one new display frame every approximately 67 ms.

## Sample code

See [`examples/esp32_uart_example.cpp`](examples/esp32_uart_example.cpp) for frame construction, checksum calculation, transmission, and button-event reception.

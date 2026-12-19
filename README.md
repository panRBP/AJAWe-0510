# AJAWe-0510 — dokumentacja publikacyjna

Zestaw dokumentacji i przykładów dla projektu firmware ATmega8L-8AU na płycie AJAWe-0510. Mapowania w tej dokumentacji pochodzą z pomiarów i testów bring-upu; nie są propozycją pinów do dowolnej wersji płytki.

## Zawartość

- [HARDWARE.md](HARDWARE.md) — opis sprzętu, zweryfikowane piny, matryce, wiersze, kolumny oraz fuse i lock bits.
- [PROTOCOL.md](PROTOCOL.md) — format ramek UART, checksum i przykładowe bajty.
- [examples/esp32_uart_example.cpp](examples/esp32_uart_example.cpp) — przykładowe wysyłanie obrazu i odbiór zdarzeń przycisków po stronie ESP32.

## Firmware

ATmega pełni rolę odbiornika gotowych pikseli i wyświetlacza multipleksowanego. Nie renderuje treści aplikacji ESP32 ani nie parsuje JSON. Odbiera ramki `0x01`, wyświetla menu SETUP BAUD/DIMM, zapisuje ustawienia w EEPROM i wysyła zdarzenia SW2/SW4 (`0x10`).

Budowanie z katalogu `bringup_ajawe_0510`:

```sh
pio run -e ajawe_0510
```

Wgrywanie przez USBasp:

```sh
pio run -e ajawe_0510 -t upload
```

Konfiguracja uploadu używa jawnego chip erase (`-e`). W odczytanym `hfuse=0xD7` bit `EESAVE=0` jest zaprogramowany, więc chip erase zachowuje EEPROM. Firmware nie zapisuje fuse’ów. Szczegóły i historię blokady oryginalnego wsadu opisuje [HARDWARE.md](HARDWARE.md).

UART ATmegi: 62 500 8N1 domyślnie albo 125 000 8N1 po wybraniu `BAUD H` i restarcie. Po zmianie baud ESP32-C3 trzeba skonfigurować oddzielnie i zrestartować oba urządzenia. Piny UART ESP32-C3 zależą od konkretnego połączenia i celowo nie są zgadywane w przykładzie.

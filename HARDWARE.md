# AJAWe-0510 — sprzęt i zweryfikowane mapowania

## MCU i programowanie

- MCU: **ATmega8L-8AU**, obudowa LQFP-32.
- Sygnatura ISP: `1E 93 07` (rozpoznawana przez avrdude jako ATmega8/ATmega8A).
- Zegar: wewnętrzny RC, nominalnie 8 MHz; `F_CPU=8000000L` jest ustawiane w `platformio.ini`.
- Programator: USBasp przez ISP.
- PB3/MOSI współdzieli funkcję SER łańcucha 74HC595 i jest zajęte podczas programowania ISP.
- UART ATmegi: PD0/RXD i PD1/TXD. Nie są to przyciski.

## Wyświetlacz i zasilanie

- 5 modułów **LEDiz788AR**, każdy 8×8 LED; razem 40 kolumn × 8 wierszy.
- Sterownik kolumn: łańcuch pięciu 74HC595.
- Przewód z czerwoną kreską zasilania jest **GND**, drugi przewód jest V+.
- `OE` każdego 74HC595 (pin 13) jest podłączone na stałe do GND; nie ma sprzętowego blankingu/PWM.
- `SRCLR` (pin 10) jest aktywne LOW i służy do wyczyszczenia rejestru przesuwającego.
- `RCLK` (pin 12) zatrzaskuje nowe dane na wyjściach.
- Bajt matrycy 0 odpowiada modułowi skrajnemu po lewej. Podczas transmisji do kaskady firmware wysyła bajty w kolejności M4, M3, M2, M1, M0.

## Piny sterujące 74HC595

| Sygnał | Pin 74HC595 | Pin MCU | Uwagi |
|---|---:|---|---|
| SER / DS | 14 | PB3 / MOSI | Dane szeregowe; przy SER jest rezystor opisany `4703`, zidentyfikowany jako 470 kΩ do GND |
| SRCLK / SHCP | 11 | PC1 | Zegar przesuwający |
| SRCLR / MR | 10 | PC2 | Aktywne LOW |
| RCLK / STCP | 12 | PC3 | Zatrzask wyjściowy |
| OE | 13 | GND | Wyjścia stale aktywne |

Firmware przesuwa 40 bitów dla wiersza, gdy wszystkie selektory wierszy są wyłączone, następnie wykonuje impuls RCLK i aktywuje wybrany wiersz.

## Wiersze

Selektory wierszy (kanały tranzystorów „5C”) są active-LOW. Poniżej tabela kanałów T oraz obserwowanego fizycznego wiersza W:

| Kanał | Pin MCU | Wiersz fizyczny |
|---|---|---|
| T1 | PB0 | W2 |
| T2 | PB6 | W1 |
| T3 | PD4 | W3 |
| T4 | PD3 | W8 |
| T5 | PD7 | W7 |
| T6 | PD6 | W4 |
| T7 | PD5 | W5 |
| T8 | PB7 | W6 |

Kolejność skanowania od góry do dołu: **W1..W8 = T2, T1, T3, T6, T7, T8, T5, T4**.

## Kolumny

Dane protokołu są logiczne: bit 0 oznacza K1, bit 7 oznacza K8, a wartość 1 oznacza „LED ma świecić”. Mapowanie bitu logicznego na fizyczny bit bajtu 74HC595:

| Kolumna | Bit logiczny | Maska fizycznego wyjścia 595 |
|---|---:|---:|
| K1 | 0 | `0x02` |
| K2 | 1 | `0x20` |
| K3 | 2 | `0x40` |
| K4 | 3 | `0x80` |
| K5 | 4 | `0x01` |
| K6 | 5 | `0x04` |
| K7 | 6 | `0x08` |
| K8 | 7 | `0x10` |

Kolumny 74HC595 są **active-LOW**: MCU odwraca zremapowany bajt przed wysłaniem, aby logiczne 1 zapalało LED. Wiersze również są **active-LOW**: niski poziom na selektorze włącza dany wiersz.

## Przyciski

Aktywne LOW, wejście z wewnętrznym pull-upem (`DDRx=0`, `PORTx=1`):

| Przycisk | Pin MCU | Znaczenie w aktualnym firmware |
|---|---|---|
| SW2 | PC0 | Normalnie zdarzenie do ESP; w SETUP następna pozycja |
| SW4 | PD2 | Normalnie zdarzenie do ESP; w SETUP zmiana wartości i zapis EEPROM |

SW1/PD0 i SW3/PD1 są liniami UART RX/TX i **nie są używane jako przyciski** w aktualnym firmware.

## UART

| Ustawienie | Prędkość | UBRR przy 8 MHz | U2X |
|---|---:|---:|---:|
| BAUD L (domyślne) | 62 500 8N1 | 7 | 0 |
| BAUD H | 125 000 8N1 | 3 | 0 |

Obie prędkości mają dokładny dzielnik przy 8 MHz. Zmiana BAUD w SETUP jest zapisywana w EEPROM, ale nowa prędkość ATmegi zaczyna obowiązywać dopiero po jej resecie. ESP32-C3 wymaga osobnej zmiany konfiguracji i restartu.

## EEPROM

| Adres | Znaczenie |
|---:|---|
| `0x00` | `baud_code`: 0 = 62 500, 1 = 125 000 |
| `0x01` | DIMM: 1..8 |
| `0x02` | magic `0xA5` |

Dla niezainicjalizowanego EEPROM firmware używa domyślnie BAUD L i DIMM 8 bez zapisu podczas startu. EEPROM jest zapisywane przy zmianie ustawień w SETUP. Jasność DIMM jest programowym PWM przez czas załączenia wiersza.

## Odczytane fuse i lock bits

Wartości odczytane podczas bring-upu:

| Bajt | Wartość | Opis z odczytu / znaczenie |
|---|---:|---|
| `lfuse` | `0x24` | `CKSEL[3:0]=0100` (wewnętrzny RC 8 MHz), `SUT[1:0]=10`; surowe `BODEN=0`, `BODLEVEL=0` |
| `hfuse` | `0xD7` | `RSTDISBL=1`, `WDTON=1`, `SPIEN=0`, `CKOPT=1`, `EESAVE=0`, `BOOTSZ[1:0]=11`, `BOOTRST=1` |
| Lock — odczyt pierwotny | `0xC0` | LB1/LB2 zaprogramowane, Lock Mode 3 |
| Lock — po chip erase / obecnie odczytane | `0xFF` | Lock bits niezaprogramowane |

Fuse są aktywne-niskie: surowe 0 oznacza bit zaprogramowany. W szczególności `SPIEN=0` pozostawia programowanie ISP włączone, a `EESAVE=0` oznacza zachowanie EEPROM podczas chip erase. `hfuse` i `lfuse` nie były zmieniane podczas bring-upu ani przy kompilacji firmware.

## Zablokowany oryginalny wsad

Przy pierwszym odczycie układ miał `lock=0xC0` (Lock Mode 3). Odczyt Flash i EEPROM przez ISP był zablokowany, więc wcześniejsze próby/zrzuty nie stanowią wiarygodnej kopii zapasowej oryginalnego programu. Wykonano chip erase, aby skasować Lock Mode 3 i umożliwić programowanie. Po erase lock bits odczytano jako `0xFF`. Fuse’y pozostały bez zmian; chip erase zachowuje EEPROM przy `EESAVE=0`.

Nie zakładaj, że oryginalny wsad da się odzyskać z wcześniejszych zrzutów. Przed zmianami fuse zawsze ponownie odczytaj wartości z konkretnego układu i sprawdź ich dekodowanie.

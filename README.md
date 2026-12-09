# Zegar szachowy (AVR / Arduino Uno)

Zegar szachowy w C na ATmega328P (Arduino Uno). Projekt jest w trakcie budowy.

![Schemat układu](img/uklad.png)

## Zadania

### Zadania A:

- [x] Podłączenie przycisków i obsługa przerwan
- [x] Podłączenie buzzlera
- [x] Ustawienie czasu przed partią
- [x] Przełączanie czasu miedzy graczami
- [x] Wprowadzic wybieranie defaultowych czasow z listy i ich ustawienie

### Zadania B:

- [x] Podłączenie diod i odliczanie czasu na przerwaniu timera
- [x] Podłączenie wyświetlacza LCD i wyświetlanie czasu oraz komunikatow
- [x] Pauza i wznowienie
- [x] Poddanie partii i koniec czasu

## Struktura projektu

```
.
├── img/
│   ├── ZadaniaChessClock.png      # rozpiska tasków
│   ├── UML_chess_clock.drawio.png # schemat UML działania zegara
│   ├── diagram_modulow.png        # diagram modułów
│   └── uklad.png                  # schemat połączeń
├── include/
│   ├── bitops.h       # makra do operacji na bitach
│   ├── buzzler.h      # obsługa brzęczyka
│   ├── czas_gracza.h  # czas graczy
│   ├── diody.h        # obsługa diod
│   ├── lcd.h          # obsługa ekranu LCD 16x2
│   ├── przyciski.h    # obsługa przycisków
│   ├── zegar.h        # zegar
│   └── pin_conf.h     # konfiguracja pinów i F_CPU
├── src/
│   ├── zegar.c        # zegar
│   ├── diody.c        # kod od obsługi diod
│   ├── lcd.c          # kod od obsługi ekranu LCD 16x2
│   ├── przyciski.c    # kod od obsługi przycisków
│   ├── buzzler.h      # kod od obsługi brzęczyka
│   ├── czas_gracza.c  # logika czasu graczy
│   └── main.c         # punkt wejścia programu
└── README.md
```

## Konfiguracja

Piny i taktowanie ustawia się w `include/pin_conf.h`:

```c
#define LED_DDR   DDRD
#define LED_PORT  PORTD
#define LED_PIN   PD2
```

`F_CPU` domyślnie wynosi `16000000UL` (Arduino Uno). Można go nadpisać flagą kompilatora.
Piny definiowane są przez nazwy portów (PD2), a nie numery Arduino (D2), dzięki czemu kod jest przenośny między Uno a gołą ATmega328P.

## Makra z `bitops.h`

| Makro                                   | Opis                                          |
| --------------------------------------- | --------------------------------------------- |
| `BIT(n)`                                | maska z jedynką na pozycji `n`                |
| `SET_BIT(reg, bit)`                     | ustawia bit na 1                              |
| `CLR_BIT(reg, bit)`                     | zeruje bit                                    |
| `TOGGLE_BIT(reg, bit)`                  | odwraca bit                                   |
| `READ_BIT(reg, bit)`                    | zwraca wartość bitu (0 lub 1)                 |
| `IS_SET` / `IS_CLR`                     | sprawdza, czy bit jest ustawiony / wyzerowany |
| `SET_MASK` / `CLR_MASK` / `TOGGLE_MASK` | operacje na wielu bitach naraz                |

## Użyte komponenty

- 4x Ledy
- 1x Breadboard
- 4x Przyciski (pushbutton)
- 1x Buzzler (pasywny)
- 4x Resystory
- 1x LCD

## Templatka pin_conf.h

```
#ifndef PIN_CONF_H
#define PIN_CONF_H

#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif // !F_CPU

/**
 * Wazny plik: tutaj beda znajdowac sie potrzebne
 * definicje pinow dla skalowalnosci aplikacji
 * oraz taktowanie ma byc przed bibl. <util/delay.h>
 *
 * ! TEN PLIK JEST TYLKO TEMPLATKĄ zmieniamy z .txt na .h
 * i bindujemy odpowiednie makra na cele naszego projektu/płytki
 *
 * Plytka: Arduino Uno
 * Piny 0-7   -> port D (PD0-PD7)
 * Piny 8-13  -> port B (PB0-PB5)
 * Piny A0-A5 -> port C (PC0-PC5)
 */

// REJESTRY PORTOW

// INFO: wejscie/wyjscie (1 = wyjscie, 0 = wejscie)
#define KIERUNEK_SZYNA_B DDRB
#define KIERUNEK_SZYNA_C DDRC
#define KIERUNEK_SZYNA_D DDRD

// INFO: zapis stanu (wyjscie) lub pull-up (wejscie)
#define STAN_PORT_B PORTB
#define STAN_PORT_C PORTC
#define STAN_PORT_D PORTD

// INFO: odczyt aktualnego stanu pinow
#define ODCZYT_PORT_B PINB
#define ODCZYT_PORT_C PINC
#define ODCZYT_PORT_D PIND

// DIODY LED (wyjscia)

// INFO: dioda 1 (zolta) - ruch gracza 1 (pin 9)
#define LED1_DDR DDRB
#define LED1_PORT PORTB
#define LED1_PIN PB1

// INFO: dioda 2 (pomaranczowa) - ruch gracza 2 (pin 8)
#define LED2_DDR DDRB
#define LED2_PORT PORTB
#define LED2_PIN PB0

// INFO: dioda 3 (czerwona) - START/PAUZA (pin 7)
#define LED3_DDR DDRD
#define LED3_PORT PORTD
#define LED3_PIN PD7

// INFO: dioda 4 (biala) - PODDANIE (pin 12)
// (pin 6 = OC0A zostawiony wolny dla Timer0)
#define LED4_DDR DDRB
#define LED4_PORT PORTB
#define LED4_PIN PB4

// INFO: wbudowana dioda "L" (pin 13)
#define LED_L_DDR DDRB
#define LED_L_PORT PORTB
#define LED_L_PIN PB5

// INFO: buzzler - (pin 10, OC1B -> sterowany przez Timer1)
#define BUZZLER_DDR DDRB
#define BUZZLER_PORT PORTB
#define BUZZLER_PIN PB2

// PRZYCISKI (wejscia z pull-upem, wcisniety = 0, drugi styk do GND)

// INFO: przycisk 1 - gracz 1 (pin 3)
#define BTN1_DDR DDRD
#define BTN1_PORT PORTD
#define BTN1_PIN PIND
#define BTN1_BIT PD3

// INFO: przycisk 2 - gracz 2 (pin 2)
#define BTN2_DDR DDRD
#define BTN2_PORT PORTD
#define BTN2_PIN PIND
#define BTN2_BIT PD2

// INFO: przycisk 3 - START/PAUZA (pin 4)
#define BTN3_DDR DDRD
#define BTN3_PORT PORTD
#define BTN3_PIN PIND
#define BTN3_BIT PD4

// INFO: przycisk 4 - PODDANIE (pin 5)
#define BTN4_DDR DDRD
#define BTN4_PORT PORTD
#define BTN4_PIN PIND
#define BTN4_BIT PD5

// LCD
#define LCD_DDR   KIERUNEK_SZYNA_C
#define LCD_PORT  STAN_PORT_C

#define LCD_RS    PC0  // A0
#define LCD_E     PC1  // A1
#define LCD_D4    PC2  // A2
#define LCD_D5    PC3  // A3
#define LCD_D6    PC4  // A4
#define LCD_D7    PC5  // A5

#endif // !PIN_CONF_H
```

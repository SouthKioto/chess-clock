#include "bitops.h"
#include "buzzler.h"
#include "czas_gracza.h"
#include "diody.h"
#include "lcd.h"
#include "pin_conf.h"
#include "przyciski.h"
#include "zegar.h"

#include <avr/interrupt.h>
#include <stdio.h>
#include <string.h>
#include <util/delay.h>

typedef enum {
  USTAWIANIE,
  STOP,
  RUCH_GR_1,
  RUCH_GR_2,
  PAUZA,
  PODDANIE,
  KONIEC_CZASU
} Stan;

CzasPredefiniowany czas = MIN_5;

static Gracze wyznaczZwyciezce() {
  return (czasAktywny() == GRACZ_1) ? GRACZ_2 : GRACZ_1;
}

static uint16_t msNaSekundy(int32_t ms) {
  if (ms <= 0) {
    return 0;
  }
  return (uint16_t)((ms + 999L) / 1000L);
}

static void pokazLcd(Stan stan) {
  static char ostatniTekst[40] = "";
  char tekst[40];

  switch (stan) {
  case USTAWIANIE:
    snprintf(tekst, sizeof(tekst), "USTAW CZAS: %02um\nG1+ G2-  START",
             (unsigned int)czasPobierzUstawiony());
    break;

  case STOP:
    snprintf(tekst, sizeof(tekst), "GOTOWY   %02u:00\nNacisnij START",
             (unsigned int)czasPobierzUstawiony());
    break;

  case RUCH_GR_1:
  case RUCH_GR_2: {
    uint16_t s1 = msNaSekundy(czasPobierz(GRACZ_1));
    uint16_t s2 = msNaSekundy(czasPobierz(GRACZ_2));
    snprintf(tekst, sizeof(tekst),
             "%cGRACZ 1   %02u:%02u\n%cGRACZ 2   %02u:%02u",
             (stan == RUCH_GR_1) ? '>' : ' ', (unsigned int)(s1 / 60),
             (unsigned int)(s1 % 60), (stan == RUCH_GR_2) ? '>' : ' ',
             (unsigned int)(s2 / 60), (unsigned int)(s2 % 60));
    break;
  }

  case PAUZA: {
    uint16_t s1 = msNaSekundy(czasPobierz(GRACZ_1));
    uint16_t s2 = msNaSekundy(czasPobierz(GRACZ_2));
    unsigned int aktywnyGracz = (czasAktywny() == GRACZ_1) ? 1U : 2U;
    snprintf(tekst, sizeof(tekst), "PAUZA   GRACZ %u\n1:%02u:%02u  2:%02u:%02u",
             aktywnyGracz, (unsigned int)(s1 / 60), (unsigned int)(s1 % 60),
             (unsigned int)(s2 / 60), (unsigned int)(s2 % 60));
    break;
  }

  case PODDANIE: {
    unsigned int przegrany = (czasAktywny() == GRACZ_1) ? 1U : 2U;
    unsigned int wygrany = (wyznaczZwyciezce() == GRACZ_1) ? 1U : 2U;
    snprintf(tekst, sizeof(tekst), "PODDANIE GR.%u\nWYGRAL GRACZ %u", przegrany,
             wygrany);
    break;
  }

  case KONIEC_CZASU: {
    unsigned int wygrany = (wyznaczZwyciezce() == GRACZ_1) ? 1U : 2U;
    snprintf(tekst, sizeof(tekst), "KONIEC CZASU!\nWYGRAL GRACZ %u", wygrany);
    break;
  }
  }

  if (strcmp(tekst, ostatniTekst) != 0) {
    strcpy(ostatniTekst, tekst);
    LcdWyczysc();
    LcdPisz(tekst);
  }
}

static void pokazStan(Stan stan) {
  diodyZgasWszystkie();

  switch (stan) {
  case USTAWIANIE:
    diodaUstaw(DIODA_PODDANIE, true);
    diodaUstaw(DIODA_START_PAUZA, true);
    break;

  case STOP:
    diodaUstaw(DIODA_START_PAUZA, true);
    break;

  case RUCH_GR_1:
    diodaUstaw(DIODA_GRACZ_1, true);
    break;

  case RUCH_GR_2:
    diodaUstaw(DIODA_GRACZ_2, true);
    break;

  case PAUZA:
    diodaUstaw(DIODA_START_PAUZA, true);
    diodaUstaw((czasAktywny() == GRACZ_1) ? DIODA_GRACZ_1 : DIODA_GRACZ_2,
               true);
    break;

  case PODDANIE:
    diodaUstaw(DIODA_PODDANIE, true);
    break;

  case KONIEC_CZASU:
    diodaUstaw(DIODA_PODDANIE, true);
    diodaUstaw((czasAktywny() == GRACZ_1) ? DIODA_GRACZ_1 : DIODA_GRACZ_2,
               true);
    break;
  }
}

static void sygnalPoddanie(void) {
  buzzlerWlacz(800);
  _delay_ms(1000);
  buzzlerWylacz();
  przyciskiPobierzZdarzenia();
}

static void sygnalKoniecCzasu(void) {
  for (uint8_t i = 0; i < 3; i++) {
    buzzlerWlacz(500);
    _delay_ms(250);
    buzzlerWylacz();
    _delay_ms(150);
  }
  przyciskiPobierzZdarzenia();
}

static void obsluzPoddanie(Stan *stanAktualny) {
  if (!zegarCzyPauza()) {
    czasPauza();
  }
  *stanAktualny = PODDANIE;
  pokazStan(*stanAktualny);
  pokazLcd(*stanAktualny);
  sygnalPoddanie();
}

static void obsluzKoniecCzasu(Stan *stanAktualny) {
  zegarPauza();
  *stanAktualny = KONIEC_CZASU;
  pokazStan(*stanAktualny);
  pokazLcd(*stanAktualny);
  sygnalKoniecCzasu();
}

int main(void) {
  diodyInit();
  przyciskiInit();
  buzzlerInit();
  zegarInit();
  lcdInit();
  sei();

  Stan stanAktualny = USTAWIANIE;

  pokazStan(stanAktualny);
  pokazLcd(stanAktualny);
  while (1) {
    uint8_t zdarzenia = przyciskiPobierzZdarzenia();

    if (stanAktualny == RUCH_GR_1 || stanAktualny == RUCH_GR_2) {
      czasAktualizuj();

      if (czasKoniec()) {
        obsluzKoniecCzasu(&stanAktualny);
        zdarzenia = 0;
      } else {
        pokazLcd(stanAktualny);
      }
    }

    if (zdarzenia != 0) {
      switch (stanAktualny) {
      case USTAWIANIE:
        // buttony:
        // przycisk1 = dodawanie czasu
        // przycisk2 = odejmowanie czasu
        // przycisk3 = ustawianie predefiniowanego czasu
        if (zdarzenia & ZDARZENIE_PODDANIE) {
          czas = (CzasPredefiniowany)((czas + 1) % COUNT);

          switch (czas) {
          case MIN_1:
            czasUstaw(1);
            break;

          case MIN_5:
            czasUstaw(5);
            break;

          case MIN_10:
            czasUstaw(10);
            break;
          case COUNT:
              break;
          }
        }

        if (zdarzenia & ZDARZENIE_GRACZ_1) {
          if (czasUstaw(czasPobierzUstawiony() + 1)) {
            buzzlerWlacz(100);
            _delay_ms(100);
            buzzlerWylacz();
          } else {
            buzzlerWlacz(500);
            _delay_ms(400);
            buzzlerWylacz();
          }
        }
        if (zdarzenia & ZDARZENIE_GRACZ_2) {
          if (czasUstaw(czasPobierzUstawiony() - 1)) {
            buzzlerWlacz(900);
            _delay_ms(100);
            buzzlerWylacz();
          } else {
            buzzlerWlacz(500);
            _delay_ms(400);
            buzzlerWylacz();
          }
        }

        if (zdarzenia & ZDARZENIE_START) {
          stanAktualny = STOP;
        }
        break;
      case STOP:
        if (zdarzenia & ZDARZENIE_START) {
          zegarWznow();
          czasStart();
          stanAktualny = RUCH_GR_1;
        } else if (zdarzenia & ZDARZENIE_PODDANIE) {
          stanAktualny = USTAWIANIE;
        }
        break;
      case RUCH_GR_1:
        if (zdarzenia & ZDARZENIE_PODDANIE) {
          obsluzPoddanie(&stanAktualny);
        } else if (zdarzenia & ZDARZENIE_START) {
          czasPauza();
          stanAktualny = PAUZA;
        } else if (zdarzenia & ZDARZENIE_GRACZ_1) {
          stanAktualny = RUCH_GR_2;
          czasPrzelacz(GRACZ_2);
        }
        break;

      case RUCH_GR_2:
        if (zdarzenia & ZDARZENIE_PODDANIE) {
          obsluzPoddanie(&stanAktualny);
        } else if (zdarzenia & ZDARZENIE_START) {
          czasPauza();
          stanAktualny = PAUZA;
        } else if (zdarzenia & ZDARZENIE_GRACZ_2) {
          stanAktualny = RUCH_GR_1;
          czasPrzelacz(GRACZ_1);
        }
        break;

      case PAUZA:
        if (zdarzenia & ZDARZENIE_PODDANIE) {
          obsluzPoddanie(&stanAktualny);
        } else if (zdarzenia & ZDARZENIE_START) {
          czasWznow();
          stanAktualny = (czasAktywny() == GRACZ_1) ? RUCH_GR_1 : RUCH_GR_2;
        }
        break;

      case PODDANIE:
      case KONIEC_CZASU:
        if (zdarzenia & ZDARZENIE_START) {
          stanAktualny = USTAWIANIE;
        }
        break;
      }

      pokazStan(stanAktualny);
      pokazLcd(stanAktualny);
    }
    _delay_ms(30);
    przyciskiReset();
  }

  return 0;
}

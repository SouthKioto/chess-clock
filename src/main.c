#include "bitops.h"
#include "buzzler.h"
#include "czas_gracza.h"
#include "diody.h"
#include "pin_conf.h"
#include "przyciski.h"
#include "zegar.h"

#include <avr/interrupt.h>
#include <util/delay.h>

typedef enum { USTAWIANIE, STOP, RUCH_GR_1, RUCH_GR_2, PODDANIE, KONIEC_CZASU } Stan;

static Gracze wyznaczZwyciezce() {
  return (czasAktywny() == GRACZ_1) ? GRACZ_2 : GRACZ_1;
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

  case PODDANIE:
    diodaUstaw(DIODA_PODDANIE, true);
    break;

  case KONIEC_CZASU:
    diodaUstaw(DIODA_PODDANIE, true);
    diodaUstaw((czasAktywny() == GRACZ_1) ? DIODA_GRACZ_1 : DIODA_GRACZ_2, true);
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
  czasAktualizuj();
  zegarPauza();
  *stanAktualny = PODDANIE;
  pokazStan(*stanAktualny);
  sygnalPoddanie();
  wyznaczZwyciezce();
}

static void obsluzKoniecCzasu(Stan *stanAktualny) {
  zegarPauza();
  *stanAktualny = KONIEC_CZASU;
  pokazStan(*stanAktualny);
  sygnalKoniecCzasu();
  wyznaczZwyciezce();
}

int main(void) {
  diodyInit();
  przyciskiInit();
  buzzlerInit();
  zegarInit();
  sei();

  Stan stanAktualny = USTAWIANIE;

  pokazStan(stanAktualny);
  while (1) {
    uint8_t zdarzenia = przyciskiPobierzZdarzenia();

    if (stanAktualny == RUCH_GR_1 || stanAktualny == RUCH_GR_2) {
      czasAktualizuj();

      if (czasKoniec()) {
        obsluzKoniecCzasu(&stanAktualny);
        zdarzenia = 0;
      }
    }

    if (zdarzenia != 0) {
      switch (stanAktualny) {
      case USTAWIANIE:
        // buttony:
        // przycisk1 = dodawanie czasu
        // przycisk2 = odejmowanie czasu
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
        } else if (zdarzenia & ZDARZENIE_GRACZ_1) {
          stanAktualny = RUCH_GR_2;
          czasPrzelacz(GRACZ_2);
        }
        break;

      case RUCH_GR_2:
        if (zdarzenia & ZDARZENIE_PODDANIE) {
          obsluzPoddanie(&stanAktualny);
        } else if (zdarzenia & ZDARZENIE_GRACZ_2) {
          stanAktualny = RUCH_GR_1;
          czasPrzelacz(GRACZ_1);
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
    }
    _delay_ms(30);
    przyciskiReset();
  }

  return 0;
}

#include "diody.h"
#include "bitops.h"
#include "pin_conf.h"

void diodyInit() {
  SET_BIT(LED1_DDR, LED1_PIN);
  SET_BIT(LED2_DDR, LED2_PIN);
  SET_BIT(LED3_DDR, LED3_PIN);
  SET_BIT(LED4_DDR, LED4_PIN);

  diodyZgasWszystkie();
}

void diodyZgasWszystkie() {
  CLR_BIT(LED1_PORT, LED1_PIN);
  CLR_BIT(LED2_PORT, LED2_PIN);
  CLR_BIT(LED3_PORT, LED3_PIN);
  CLR_BIT(LED4_PORT, LED4_PIN);
}

void diodaUstaw(Dioda dioda, char wlacz) {
  switch (dioda) {
  case DIODA_GRACZ_1:
    if (wlacz) {
      SET_BIT(LED1_PORT, LED1_PIN);
    } else {
      CLR_BIT(LED1_PORT, LED1_PIN);
    }
    break;

  case DIODA_GRACZ_2:
    if (wlacz) {
      SET_BIT(LED2_PORT, LED2_PIN);
    } else {
      CLR_BIT(LED2_PORT, LED2_PIN);
    }
    break;

  case DIODA_START_PAUZA:
    if (wlacz) {
      SET_BIT(LED3_PORT, LED3_PIN);
    } else {
      CLR_BIT(LED3_PORT, LED3_PIN);
    }
    break;

  case DIODA_PODDANIE:
    if (wlacz) {
      SET_BIT(LED4_PORT, LED4_PIN);
    } else {
      CLR_BIT(LED4_PORT, LED4_PIN);
    }
    break;
  }
}
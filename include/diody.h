#ifndef DIODY_H
#define DIODY_H

typedef enum {
  DIODA_GRACZ_1,
  DIODA_GRACZ_2,
  DIODA_START_PAUZA,
  DIODA_PODDANIE
} Dioda;

void diodyInit();
void diodyZgasWszystkie();
void diodaUstaw(Dioda dioda, char wlacz);

#endif // !DIODY_H

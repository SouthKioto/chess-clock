#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

void zegarInit();

void zegarPauza();
void zegarWznow();
char zegarCzyPauza();

int32_t zegarMs();

#endif

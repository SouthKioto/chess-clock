#ifndef ZEGAR_H
#define ZEGAR_H
#include <stdint.h>

void zegarInit();

void zegarPauza();
void zegarWznow();
char zegarCzyPauza();

int32_t zegarMs();

#endif

#include "pin_conf.h"
#include "bitops.h"
#include "lcd.h"

#include <stdint.h>
#include <util/atomic.h>
#include <util/delay.h>

#define LCD_DDR   KIERUNEK_SZYNA_C
#define LCD_PORT  STAN_PORT_C

#define LCD_RS    PC0  // A0
#define LCD_E     PC1  // A1
#define LCD_D4    PC2  // A2
#define LCD_D5    PC3  // A3
#define LCD_D6    PC4  // A4
#define LCD_D7    PC5  // A5

#define LCD_DATA_MASK (BIT(LCD_D4) | BIT(LCD_D5) | BIT(LCD_D6) | BIT(LCD_D7))
#define LCD_ALL_MASK  (BIT(LCD_RS) | BIT(LCD_E) | LCD_DATA_MASK)

static void lcdWyslijPolbajt(uint8_t polbajt, uint8_t rs) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (rs) {
      SET_BIT(LCD_PORT, LCD_RS);
    } else {
      CLR_BIT(LCD_PORT, LCD_RS);
    }

    CLR_MASK(LCD_PORT, LCD_DATA_MASK);

    if (IS_SET(polbajt, 0)) SET_BIT(LCD_PORT, LCD_D4);
    if (IS_SET(polbajt, 1)) SET_BIT(LCD_PORT, LCD_D5);
    if (IS_SET(polbajt, 2)) SET_BIT(LCD_PORT, LCD_D6);
    if (IS_SET(polbajt, 3)) SET_BIT(LCD_PORT, LCD_D7);

    SET_BIT(LCD_PORT, LCD_E);
    _delay_us(1);
    CLR_BIT(LCD_PORT, LCD_E);
  }

  _delay_us(50);
}

static void lcdWyslijBajt(uint8_t bajt, uint8_t rs) {
  lcdWyslijPolbajt(bajt >> 4, rs);
  lcdWyslijPolbajt(bajt & 0x0F, rs);
}

static void lcdKomenda(uint8_t cmd) { lcdWyslijBajt(cmd, 0); }

static void lcdZnak(char znak) { lcdWyslijBajt((uint8_t)znak, 1); }

void lcdInit(void) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    SET_MASK(LCD_DDR, LCD_ALL_MASK);
    CLR_MASK(LCD_PORT, LCD_ALL_MASK);
  }

  _delay_ms(50);

  // Sekwencja startowa HD44780 dla trybu 4-bitowego
  lcdWyslijPolbajt(0x03, 0);
  _delay_ms(5);
  lcdWyslijPolbajt(0x03, 0);
  _delay_us(150);
  lcdWyslijPolbajt(0x03, 0);
  _delay_us(150);
  lcdWyslijPolbajt(0x02, 0); // tryb 4-bit
  _delay_us(150);

  lcdKomenda(0x28); // 4-bit, 2 linie, matryca 5x8
  lcdKomenda(0x0C); // Ekran ON, kursor OFF
  lcdKomenda(0x06); // Przesuwanie kursora w prawo
  LcdWyczysc();
}

void LcdWyczysc(void) {
  lcdKomenda(0x01);
  _delay_ms(2);
}

void LcdPisz(char *tekst) {
  if (!tekst) {
    return;
  }

  while (*tekst) {
    if (*tekst == '\n') {
      lcdKomenda(0xC0);
    } else {
      lcdZnak(*tekst);
    }
    tekst++;
  }
}
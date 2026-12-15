#ifndef SSD1306_H
#define SSD1306_H
#include "main.h"

void ssd1306_init(void);
void ssd1306_clear(void);
void ssd1306_text(int x, int y, const char *s, int scale);
void ssd1306_text_center(int y, const char *s, int scale);
int  ssd1306_update(void);   /* 0 = OK, 1 = I2C hiba */

#endif

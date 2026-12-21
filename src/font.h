#ifndef ASGORE_FONT_H
#define ASGORE_FONT_H

#include <stdint.h>

void font_draw_text(const char *str, int16_t x, int16_t y, uint8_t color, uint8_t scale);
void font_draw_centered(const char *str, int16_t center_x, int16_t y, uint8_t color, uint8_t scale);

#endif /* ASGORE_FONT_H */

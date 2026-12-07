#ifndef RLE8_H
#define RLE8_H

#include "BMP_types.h"
#include "LCD_general.h"
#include "exception.h"
#include <stdint.h>

RGBQUAD nxt_color();
void read_colors(uint8_t count);
RGBQUAD *get_pallet();
COLOR rgb888_to_rgb565(RGBQUAD val);

void decode_rle8();
void decode_encoded(int count, int value, Coordinate *coord);
void decode_absolute(int value, Coordinate *coord);
void move_delta(Coordinate *coord);

#endif // !RLE8_H

#ifndef RLE8_H
#define RLE8_H

#include "BMP_types.h"
#include "LCD_general.h"
#include "exception.h"
#include <stdint.h>

typedef struct {
   uint32_t red;
   uint32_t green;
   uint32_t blue;
} RGBSUM;

RGBQUAD nxt_color();
void read_colors(uint8_t count);
RGBQUAD *get_pallet();
COLOR sum_to_rgb565(RGBSUM val);
void get_scale(int width, int height);
void decode_rle8();
void decode_encoded(int count, int value, Coordinate *coord);
void decode_absolute(int value, Coordinate *coord);
void move_delta(Coordinate *coord);

#endif // !RLE8_H

#ifndef RLE8_H
#define RLE8_H

#include "BMP_types.h"
#include "LCD_general.h"
#include <stdint.h>

typedef struct {
   uint32_t red;
   uint32_t green;
   uint32_t blue;
   uint16_t count;
} RGBSUM;

typedef struct {
   uint8_t count;
   uint8_t value;
} RleCommand;

int read_colors(uint16_t count);
COLOR sum_to_rgb565(RGBSUM val);
int decode_rle8(const BITMAPFILEHEADER *file_hdr,
                const BITMAPINFOHEADER *info_hdr);

#endif

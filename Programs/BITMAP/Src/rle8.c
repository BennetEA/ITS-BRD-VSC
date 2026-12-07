#include "rle8.h"
#include "BMP_types.h"
#include "LCD_GUI.h"
#include "LCD_general.h"
#include "error.h"
#include "errorhandler.h"
#include "exception.h"
#include "input.h"
#include <stdint.h>
#include <stdlib.h>

#define COLOR_BYTE_SIZE

static RGBQUAD pallet[256];
static uint8_t size;

RGBQUAD nxt_color() {
   RGBQUAD color;

   color.rgbBlue = nxt_chr();
   color.rgbGreen = nxt_chr();
   color.rgbRed = nxt_chr();
   nxt_chr();

   return color;
}

void read_colors(uint8_t count) {
   if (count == 0) {
      count = 255;
   }
   for (int i = 0; i <= count; i++) {
      pallet[i] = nxt_color();
   }
   size = count;
}

void decode_rle8(void) {
   Coordinate coord = {0, LCD_HEIGHT - 1};

   while (1) {
      int count = nxt_chr();
      int value = nxt_chr();

      if (count != 0) {
         decode_encoded(count, value, &coord);
      } else {
         switch (value) {
         case 0:
            coord.x = 0;
            coord.y--;
            break;

         case 1:
            return;

         case 2:
            move_delta(&coord);
            break;

         default:
            decode_absolute(value, &coord);
            break;
         }
      }
   }
}

COLOR rgb888_to_rgb565(RGBQUAD val) {
   COLOR color = 0;
   color |= val.rgbRed << 8;
   color |= val.rgbGreen << 3;
   color |= val.rgbBlue >> 3;

   return color;
}
void decode_encoded(int count, int value, Coordinate *coord) {
   for (int i = 0; i < count; i++) {
      COLOR color = rgb888_to_rgb565(pallet[value]);
      GUI_drawPoint(*coord, color, DOT_PIXEL_1X1, DOT_FILL_AROUND);
      coord->x += 1;
   }
}

void decode_absolute(int value, Coordinate *coord) {
   for (int i = 0; i < value; i++) {
      COLOR color = rgb888_to_rgb565(pallet[nxt_chr()]);
      GUI_drawPoint(*coord, color, DOT_PIXEL_1X1, DOT_FILL_AROUND);
   }
}

void move_delta(Coordinate *coord) {
   uint8_t dx = nxt_chr();
   uint8_t dy = nxt_chr();

   coord->x += dx;
   coord->y -= dy;
}

#include "rle8.h"
#include "BMP_types.h"
#include "LCD_GUI.h"
#include "LCD_general.h"
#include "error.h"
#include "errorhandler.h"
#include "exception.h"
#include "input.h"
#include "usbd_def.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define COLOR_BYTE_SIZE

static RGBQUAD pallet[256];
static uint8_t size;
static uint16_t line[LCD_WIDTH];

static RGBSUM pixel_sum[LCD_WIDTH];
static int scale;
static int x;
static int y;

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

void get_scale(int width, int height) {
   int scale_x = (width + LCD_WIDTH - 1) / LCD_WIDTH;
   int scale_y = (height + LCD_HEIGHT - 1) / LCD_HEIGHT;

   scale = MAX(scale_x, scale_y);
}

void decode_rle8(void) {
   GUI_clear(BLACK);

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
            x = 0;
            if (++y >= scale) {
               for (int i = 0; i < LCD_WIDTH; i++) {
                  line[i] = sum_to_rgb565(pixel_sum[i]);
               }
               GUI_WriteLine(coord, LCD_WIDTH, line);
               memset(pixel_sum, 0, sizeof(pixel_sum));
               y = 0;
               coord.y--;
            }
            break;

         case 1:
            while (coord.y >= 0) {
               for (int i = 0; i < LCD_WIDTH; i++) {
                  line[i] = sum_to_rgb565(pixel_sum[i]);
               }
               GUI_WriteLine(coord, LCD_WIDTH, line);
               memset(pixel_sum, 0, sizeof(pixel_sum));
               y = 0;
               coord.y--;
            }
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

COLOR sum_to_rgb565(RGBSUM val) {
   uint8_t red = val.red / (scale * scale);
   uint8_t green = val.green / (scale * scale);
   uint8_t blue = val.blue / (scale * scale);

   return ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);
}
void decode_encoded(int count, int value, Coordinate *coord) {
   for (int i = 0; i < count; i++) {
      pixel_sum[coord->x].red += pallet[value].rgbRed;
      pixel_sum[coord->x].green += pallet[value].rgbGreen;
      pixel_sum[coord->x].blue += pallet[value].rgbBlue;

      if (++x >= scale) {
         coord->x++;
         x = 0;
      }
   }
}

void decode_absolute(int value, Coordinate *coord) {
   for (int i = 0; i < value; i++) {
      int value = nxt_chr();
      pixel_sum[coord->x].red += pallet[value].rgbRed;
      pixel_sum[coord->x].green += pallet[value].rgbGreen;
      pixel_sum[coord->x].blue += pallet[value].rgbBlue;

      if (++x >= scale) {
         coord->x++;
         x = 0;
      }
   }
}

void move_delta(Coordinate *coord) {
   uint8_t dx = nxt_chr();
   uint8_t dy = nxt_chr();

   coord->x += dx;
   coord->y -= dy;
}

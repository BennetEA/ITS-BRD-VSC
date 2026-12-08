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
static uint16_t line[LCD_WIDTH];

static RGBSUM pixel_sum[LCD_WIDTH];
static int scale;
static int source_x = 0;
static int source_y;

RGBQUAD nxt_color() {
   RGBQUAD color;

   color.rgbBlue = nxt_chr();
   color.rgbGreen = nxt_chr();
   color.rgbRed = nxt_chr();
   nxt_chr();

   return color;
}

void read_colors(uint16_t count) {
   if (count == 0) {
      count = 256;
   }

   if (count > 256) {
      return;
   }

   for (int i = 0; i < count; i++) {
      pallet[i] = nxt_color();
   }
}

void get_scale(int width, int height) {
   source_y = height - 1;
   int scale_x = (width + LCD_WIDTH - 1) / LCD_WIDTH;
   int scale_y = (height + LCD_HEIGHT - 1) / LCD_HEIGHT;

   scale = MAX(scale_x, scale_y);
}

void decode_rle8(void) {
   GUI_clear(BLACK);

   while (1) {
      int count = nxt_chr();
      int value = nxt_chr();

      if (count != 0) {
         decode_encoded(count, value);
      } else {
         switch (value) {
         case 0:
            int old_target_y = source_y / scale;
            --source_y;
            int new_target_y = source_y / scale;
            source_x = 0;

            if (old_target_y != new_target_y) {
               for (int i = 0; i < LCD_WIDTH; i++) {
                  line[i] = sum_to_rgb565(pixel_sum[i]);
               }
               Coordinate coord = {0, old_target_y};
               GUI_WriteLine(coord, LCD_WIDTH, line);
               memset(pixel_sum, 0, sizeof(pixel_sum));
            }
            break;

         case 1:
            if (pixel_sum[0].count > 0) {
               for (int i = 0; i < LCD_WIDTH; i++) {
                  line[i] = sum_to_rgb565(pixel_sum[i]);
               }
               Coordinate coord = {0, source_y / scale};
               GUI_WriteLine(coord, LCD_WIDTH, line);
            }
            return;

         case 2:
            move_delta();
            break;

         default:
            decode_absolute(value);
            break;
         }
      }
   }
}

COLOR sum_to_rgb565(RGBSUM val) {
   if (val.count == 0) {
      return BLACK;
   }

   uint8_t red = val.red / val.count;
   uint8_t green = val.green / val.count;
   uint8_t blue = val.blue / val.count;

   return ((COLOR)(red >> 3) << 11) | ((COLOR)(green >> 2) << 5) | (blue >> 3);
}

void decode_encoded(int count, int value) {
   for (int i = 0; i < count; i++) {
      process_pixel(value);
   }
}

void decode_absolute(int count) {
   for (int i = 0; i < count; i++) {
      int value = nxt_chr();

      if (value < 0 || value > 255) {
         return;
      }

      process_pixel((uint8_t)value);
   }

   if (count % 2 != 0) {
      nxt_chr();
   }
}

void process_pixel(uint8_t color_index) {
   int target_x = source_x / scale;

   if (target_x >= 0 && target_x < LCD_WIDTH) {
      RGBQUAD color = pallet[color_index];

      pixel_sum[target_x].red += color.rgbRed;
      pixel_sum[target_x].green += color.rgbGreen;
      pixel_sum[target_x].blue += color.rgbBlue;
      pixel_sum[target_x].count++;
   }

   source_x++;
}

void move_delta() {
   uint8_t dx = nxt_chr();
   uint8_t dy = nxt_chr();

   if (dx < 0 || dy < 0) {
      return;
   }
   source_x += dx;
   source_y -= dy;
}

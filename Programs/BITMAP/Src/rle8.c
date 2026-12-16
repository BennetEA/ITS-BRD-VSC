#include "rle8.h"
#include "BMP_types.h"
#include "LCD_GUI.h"
#include "errorhandler.h"
#include "input.h"
#include <string.h>

#define MAX_SCALE 5
#define RLE8_DEPTH 8
#define RED_SHIFT 11U
#define GREEN_SHIFT 5U

static RGBQUAD palette[MAX_COLOR_TABLE_SIZE];
static uint16_t color_count;
static COLOR line[LCD_WIDTH];
static RGBSUM pixel_sum[LCD_WIDTH];
static int scale;
static int source_width;
static int source_x;
static int source_y;
static uint32_t bytes_left;

int read_colors(uint16_t count) {
   if (count == 0) {
      color_count = MAX_COLOR_TABLE_SIZE;
   } else {
      color_count = count;
   }

   CHECK_OR_RETURN(color_count <= MAX_COLOR_TABLE_SIZE, COL_TAB_ERR);

   return CHECK(read_file((char *)palette, sizeof(RGBQUAD), color_count) ==
                    color_count,
                READ_ERR);
}

static int get_scale(const BITMAPINFOHEADER *info_hdr) {
   source_width = info_hdr->biWidth;
   int height = info_hdr->biHeight;
   CHECK_OR_RETURN(source_width > 0 && source_width <= MAX_SCALE * LCD_WIDTH &&
                       height > 0 && height <= MAX_SCALE * LCD_HEIGHT,
                   IMG_SIZE_ERR);

   int scale_x = (source_width + LCD_WIDTH - 1) / LCD_WIDTH;
   int scale_y = (height + LCD_HEIGHT - 1) / LCD_HEIGHT;
   scale = scale_x > scale_y ? scale_x : scale_y;
   source_x = 0;
   source_y = height - 1;
   memset(pixel_sum, 0, sizeof(pixel_sum));
   return EOK;
}

COLOR sum_to_rgb565(RGBSUM val) {
   if (val.count == 0) {
      return BLACK;
   }

   uint32_t red = val.red / val.count;
   uint32_t green = val.green / val.count;
   uint32_t blue = val.blue / val.count;
   return (COLOR)(((red >> 3U) << RED_SHIFT) | ((green >> 2U) << GREEN_SHIFT) |
                  (blue >> 3U));
}

static void move_to_row(int next_y) {
   if (source_y >= 0 && (next_y < 0 || source_y / scale != next_y / scale)) {
      for (int i = 0; i < LCD_WIDTH; i++) {
         line[i] = sum_to_rgb565(pixel_sum[i]);
      }
      Coordinate coord = {0, (POINT)(source_y / scale)};
      GUI_WriteLine(coord, LCD_WIDTH, line);
      memset(pixel_sum, 0, sizeof(pixel_sum));
   }
   source_y = next_y;
}

static void process_pixel(uint8_t color_index) {
   int target_x = source_x / scale;
   RGBQUAD color = palette[color_index];
   pixel_sum[target_x].red += color.rgbRed;
   pixel_sum[target_x].green += color.rgbGreen;
   pixel_sum[target_x].blue += color.rgbBlue;
   pixel_sum[target_x].count++;
   source_x++;
}

static int read_byte(void) {
   if (bytes_left == 0) {
      return -1;
   }
   --bytes_left;
   return nxt_chr();
}

static int decode_absolute(int count) {
   CHECK_OR_RETURN(count <= source_width - source_x, FORMAT_ERR);
   for (int i = 0; i < count; i++) {
      int value = read_byte();
      CHECK_OR_RETURN(value >= 0, READ_ERR);
      CHECK_OR_RETURN(value < color_count, INDEX_ERR);
      process_pixel((uint8_t)value);
   }

   if (count % 2 != 0) {
      CHECK_OR_RETURN(read_byte() >= 0, READ_ERR);
      CHECK_OR_RETURN(read_byte() == 0, FORMAT_ERR);
   }
   return EOK;
}

static int move_delta(void) {
   int delta_x = read_byte();
   int delta_y = read_byte();
   CHECK_OR_RETURN(delta_x >= 0 && delta_y >= 0, READ_ERR);
   CHECK_OR_RETURN(delta_x <= source_width - source_x && delta_y <= source_y,
                   FORMAT_ERR);
   source_x += delta_x;
   move_to_row(source_y - delta_y);
   return EOK;
}

static int decode_encoded(RleCommand command) {
   CHECK_OR_RETURN(command.count <= source_width - source_x, FORMAT_ERR);
   CHECK_OR_RETURN(command.value < color_count, INDEX_ERR);
   for (int i = 0; i < command.count; i++) {
      process_pixel(command.value);
   }
   return EOK;
}

static int decode_escape(int value) {
   switch (value) {
   case 0:
      source_x = 0;
      move_to_row(source_y - 1);
      return EOK;
   case 2:
      return move_delta();
   default:
      return decode_absolute(value);
   }
}

static int decode_pixels(void) {
   while (1) {
      RleCommand command;
      CHECK_OR_RETURN(bytes_left >= sizeof(command), READ_ERR);
      CHECK_OR_RETURN(read_file((char *)&command, sizeof(command), 1) == 1,
                      READ_ERR);
      bytes_left -= sizeof(command);
      if (command.count == 0 && command.value == 1) {
         move_to_row(-1);
         return EOK;
      }
      CHECK_OR_RETURN(source_y >= 0, FORMAT_ERR);
      int result = command.count == 0 ? decode_escape(command.value)
                                      : decode_encoded(command);
      if (result != EOK) {
         return result;
      }
   }
}

static int read_palette(const BITMAPFILEHEADER *file_hdr,
                        const BITMAPINFOHEADER *info_hdr) {
   CHECK_OR_RETURN(info_hdr->biClrUsed <= MAX_COLOR_TABLE_SIZE, COL_TAB_ERR);
   uint32_t colors =
       info_hdr->biClrUsed == 0 ? MAX_COLOR_TABLE_SIZE : info_hdr->biClrUsed;
   uint32_t offset =
       sizeof(*file_hdr) + sizeof(*info_hdr) + (colors * sizeof(RGBQUAD));
   CHECK_OR_RETURN(offset <= file_hdr->bfOffBits &&
                       file_hdr->bfOffBits < file_hdr->bfSize,
                   HEADER_ERR);
   RETURN_ON_ERROR(read_colors((uint16_t)colors));
   while (offset < file_hdr->bfOffBits) {
      CHECK_OR_RETURN(nxt_chr() >= 0, READ_ERR);
      ++offset;
   }
   return EOK;
}

int decode_rle8(const BITMAPFILEHEADER *file_hdr,
                const BITMAPINFOHEADER *info_hdr) {
   CHECK_OR_RETURN(info_hdr->biBitCount == RLE8_DEPTH &&
                       info_hdr->biCompression == BI_RLE8,
                   UNSUPPORTED_FORMAT_ERR);
   RETURN_ON_ERROR(get_scale(info_hdr));
   RETURN_ON_ERROR(read_palette(file_hdr, info_hdr));
   bytes_left = file_hdr->bfSize - file_hdr->bfOffBits;
   if (info_hdr->biSizeImage != 0) {
      CHECK_OR_RETURN(info_hdr->biSizeImage <= bytes_left, HEADER_ERR);
      bytes_left = info_hdr->biSizeImage;
   }
   GUI_clear(BLACK);
   return decode_pixels();
}

/**
 ******************************************************************************
 * @file    main.c  --  Starthilfe zur BITMAP-Uebung
 * @brief   Rahmenprogramm, das den Studierenden als Starthilfe uebergeben wird.
 *
 *          Diese Version leistet bereits:
 *            1. Transport waehlen (S7/PF7 = USB-CDC, S6/PF6 = UART-via-USB)
 *               und initialisieren: ask_transport() + init_input(); danach
 *               Hilfetext (show_s5_hint()) und Warten auf S5 (PF5), bevor das
 *               erste Bild uebertragen wird
 *            2. BITMAP-Header der naechsten Datei einlesen, pruefen und die
 *               Infos auf dem LCD-Display ausgeben: input_file_header()
 *               aus fileHeader.c
 *            3. danach wird per Tastendruck S5 (PF5) das naechste Bild
 *               angefordert -- das Warten auf S5 passiert in
 *               input_file_header() (wait_for_s_i(5)), ein Tastendruck
 *               (egal wie lange) genuegt; die naechste Schleifeniteration
 *               liest das Bild ueber open_nxt_file() ein
 *
 ******************************************************************************
 */

#include "LCD_GUI.h"
#include "LCD_Touch.h"
#include "error.h"
#include "errorhandler.h" /* EOK */
#include "fileHeader.h"   /* input_file_header */
#include "fontsFLASH.h"
#include "headers.h"
#include "init.h"
#include "input.h" /* ask_transport, init_input */
#include "lcd.h"
#include "rle8.h"
#include "usb_clock_config.h"
#include <timer.h>

/**
 * @brief  Main program
 * @param  None
 * @retval None
 */

int main(void) {
   initITSboard();
   switch_to_168_MHz();
   initTimer();
   GUI_init(DEFAULT_BRIGHTNESS);
   TP_Init(false);
   if (!checkVersionFlashFonts()) {
      Error_Handler();
   }
   transport_t transport = ask_transport();
   init_input(transport);
   show_s5_hint();

   BITMAPFILEHEADER file_hdr;
   BITMAPINFOHEADER info_hdr;

   while (1) {
      if (input_file_header() == EOK && get_file_hdr(&file_hdr) == EOK &&
          get_info_hdr(&info_hdr) == EOK) {
         (void)decode_rle8(&file_hdr, &info_hdr);
      }
      wait_for_s_i(BUTTON_S5);
   }
}

// EOF

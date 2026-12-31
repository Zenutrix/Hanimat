/**
 * @file lv_conf.h
 * LVGL 8.3.x config — HANIMAT ESP32 + ILI9341 320x240
 */
#if 1  /* Set to 1 to enable */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/*===========================================================================
   COLOR
 *=========================================================================*/
#define LV_COLOR_DEPTH      16
/* Must be 1 for Adafruit ILI9341 on ESP32 (ESP32=little-endian, ILI9341 SPI=big-endian).
   Passed as bigEndian=true to tft.writePixels() in the flush callback. */
#define LV_COLOR_16_SWAP    1
#define LV_COLOR_SCREEN_TRANSP 0
#define LV_COLOR_MIX_ROUND_OFS 0

/*===========================================================================
   MEMORY
 *=========================================================================*/
#define LV_MEM_CUSTOM       0
#define LV_MEM_SIZE        (32 * 1024U)   /* 32 KB LVGL-Objektspeicher (statischer RAM!). Spitzenverbrauch steht minuetlich im Log ("LVGL: ...") */
#define LV_MEM_ADR          0
#define LV_MEM_AUTO_DEFRAG  1
#define LV_MEM_BUF_MAX_NUM 16
#define LV_MEMCPY_MEMSET_STD 0

/*===========================================================================
   HAL
 *=========================================================================*/
#define LV_DISP_DEF_REFR_PERIOD  33   /* ms — ~30 fps */
#define LV_INDEV_DEF_READ_PERIOD 30   /* ms */

/* millis()-based tick — no manual lv_tick_inc() needed */
#define LV_TICK_CUSTOM      1
#define LV_TICK_CUSTOM_INCLUDE    "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR  ((uint32_t)millis())

#define LV_USE_USER_DATA    1
#define LV_ENABLE_GC        0

/*===========================================================================
   RENDERING
 *=========================================================================*/
#define LV_USE_ANIMATION    0
#define LV_USE_SHADOW       0
#define LV_SHADOW_CACHE_SIZE 0
#define LV_CIRCLE_CACHE_SIZE 4
#define LV_IMG_CACHE_DEF_SIZE 0
#define LV_GRADIENT_MAX_STOPS 2
#define LV_GRAD_CACHE_DEF_SIZE 0

/*===========================================================================
   COMPILER / PLATFORM
 *=========================================================================*/
#define LV_BIG_ENDIAN_SYSTEM        0
#define LV_ATTRIBUTE_MEM_ALIGN_SIZE 1
#define LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_LARGE_CONST
#define LV_ATTRIBUTE_LARGE_RAM_ARRAY
#define LV_ATTRIBUTE_FAST_MEM
#define LV_ATTRIBUTE_DMA

/*===========================================================================
   LOGGING / ASSERTS — all off to save RAM/flash
 *=========================================================================*/
#define LV_USE_LOG              0
#define LV_USE_ASSERT_NULL      0
#define LV_USE_ASSERT_MALLOC    0
#define LV_USE_ASSERT_STYLE     0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ       0
#define LV_ASSERT_HANDLER_INCLUDE <stdint.h>
#define LV_ASSERT_HANDLER       while(1);

/*===========================================================================
   FONTS — Montserrat subset (only what HANIMAT uses)
 *=========================================================================*/
#define LV_FONT_MONTSERRAT_8    0
#define LV_FONT_MONTSERRAT_10   0   /* nicht verwendet */
#define LV_FONT_MONTSERRAT_12   0   /* ersetzt durch src/fonts (tools/gen_fonts.py) */
#define LV_FONT_MONTSERRAT_14   0
#define LV_FONT_MONTSERRAT_16   0
#define LV_FONT_MONTSERRAT_18   0
#define LV_FONT_MONTSERRAT_20   0
#define LV_FONT_MONTSERRAT_22   0
#define LV_FONT_MONTSERRAT_24   0
#define LV_FONT_MONTSERRAT_26   0
#define LV_FONT_MONTSERRAT_28   0
#define LV_FONT_MONTSERRAT_30   0
#define LV_FONT_MONTSERRAT_32   0
#define LV_FONT_MONTSERRAT_34   0
#define LV_FONT_MONTSERRAT_36   0
#define LV_FONT_MONTSERRAT_38   0
#define LV_FONT_MONTSERRAT_40   0
#define LV_FONT_MONTSERRAT_42   0
#define LV_FONT_MONTSERRAT_44   0
#define LV_FONT_MONTSERRAT_46   0
#define LV_FONT_MONTSERRAT_48   0
#define LV_FONT_MONTSERRAT_12_SUBPX           0
#define LV_FONT_MONTSERRAT_28_COMPRESSED      0
#define LV_FONT_DEJAVU_16_PERSIAN_HEBREW      0
#define LV_FONT_SIMSUN_16_CJK                 0
#define LV_FONT_UNSCII_8                      0
#define LV_FONT_UNSCII_16                     0
/* Eigene Montserrat-Schriften mit Umlauten und Euro (src/fonts, erzeugt von tools/gen_fonts.py) */
#define LV_FONT_CUSTOM_DECLARE  LV_FONT_DECLARE(hanimat_font_12) LV_FONT_DECLARE(hanimat_font_14) \
    LV_FONT_DECLARE(hanimat_font_16) LV_FONT_DECLARE(hanimat_font_22) LV_FONT_DECLARE(hanimat_font_28) \
    LV_FONT_DECLARE(hanimat_num_40) LV_FONT_DECLARE(hanimat_num_48)
#define LV_FONT_DEFAULT &hanimat_font_14

/*===========================================================================
   TEXT
 *=========================================================================*/
#define LV_TXT_ENC LV_TXT_ENC_UTF8
#define LV_TXT_BREAK_CHARS               " ,.;:-_"
#define LV_TXT_LINE_BREAK_LONG_LEN       0
#define LV_TXT_LINE_BREAK_LONG_PRE_MIN_LEN  3
#define LV_TXT_LINE_BREAK_LONG_POST_MIN_LEN 3
#define LV_TXT_COLOR_CMD                 "#"
#define LV_USE_BIDI                      0
#define LV_USE_ARABIC_PERSIAN_CHARS      0

/*===========================================================================
   WIDGETS — only what HANIMAT needs
 *=========================================================================*/
#define LV_USE_ARC          0
#define LV_USE_ANIMIMG      0
#define LV_USE_BAR          1   /* dispense progress bar */
#define LV_USE_BTN          0
#define LV_USE_BTNMATRIX    0
#define LV_USE_CANVAS       0
#define LV_USE_CHECKBOX     0
#define LV_USE_DROPDOWN     0
#define LV_USE_IMG          0
#define LV_USE_LABEL        1
#define LV_USE_LINE         1   /* Haken im Ausgabe-/Update-fertig-Screen */
#define LV_USE_ROLLER       0
#define LV_USE_SLIDER       0
#define LV_USE_SWITCH       0
#define LV_USE_TEXTAREA     0
#define LV_USE_TABLE        0

/*===========================================================================
   LAYOUTS
 *=========================================================================*/
#define LV_USE_FLEX         0
#define LV_USE_GRID         0

/*===========================================================================
   EXTRA COMPONENTS — all off
 *=========================================================================*/
#define LV_USE_CALENDAR     0
#define LV_USE_CHART        0
#define LV_USE_COLORWHEEL   0
#define LV_USE_IMGBTN       0
#define LV_USE_KEYBOARD     0
#define LV_USE_LED          0
#define LV_USE_LIST         0
#define LV_USE_MENU         0
#define LV_USE_METER        0
#define LV_USE_MSGBOX       0
#define LV_USE_SPAN         0
#define LV_USE_SPINBOX      0
#define LV_USE_SPINNER      0
#define LV_USE_TABVIEW      0
#define LV_USE_TILEVIEW     0
#define LV_USE_WIN          0

/*===========================================================================
   THEMES
 *=========================================================================*/
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE  1   /* minimal styling, we manage colors manually */
#define LV_USE_THEME_MONO    0

/*===========================================================================
   3rd PARTY — all off
 *=========================================================================*/
#define LV_USE_FS_STDIO     0
#define LV_USE_FS_POSIX     0
#define LV_USE_FS_WIN32     0
#define LV_USE_FS_FATFS     0
#define LV_USE_PNG          0
#define LV_USE_BMP          0
#define LV_USE_JPG          0
#define LV_USE_GIF          0
#define LV_USE_QRCODE       0
#define LV_USE_FREETYPE     0
#define LV_USE_RLOTTIE      0
#define LV_USE_GPU_STM32_DMA2D  0
#define LV_USE_GPU_SWM341_DMA2D 0
#define LV_USE_GPU_NXP_PXP      0
#define LV_USE_GPU_NXP_VG_LITE  0
#define LV_USE_GPU_SDL          0

/*===========================================================================
   OTHERS
 *=========================================================================*/
#define LV_USE_SNAPSHOT     0
#define LV_USE_MONKEY       0
#define LV_USE_GRIDNAV      0
#define LV_USE_FRAGMENT     0
#define LV_USE_IMGFONT      0
#define LV_USE_MSG          0
#define LV_USE_IME_PINYIN   0
#define LV_BUILD_EXAMPLES   0

#endif /* LV_CONF_H */
#endif /* Enable */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Sim build flags */
#if defined(SIM_BUILD)
#define LV_USE_SDL 1
#define LV_SDL_INCLUDE_PATH "SDL2/SDL.h"
#define LV_MEM_CUSTOM 1
#define LV_MEM_CUSTOM_INCLUDE <stdlib.h>
#define LV_MEM_CUSTOM_ALLOC malloc
#define LV_MEM_CUSTOM_FREE free
#define LV_COLOR_16_SWAP 0
#endif

/* Color settings */
#define LV_COLOR_DEPTH     16
#ifndef SIM_BUILD
#define LV_COLOR_16_SWAP   1
#endif

/* Memory settings */
#ifndef SIM_BUILD
#define LV_MEM_CUSTOM      0
#define LV_MEM_SIZE        (32U * 1024U)
#endif

/* HAL settings */
#define LV_DISP_DEF_REFR_PERIOD   30
#define LV_INDEV_DEF_READ_PERIOD  20

#ifndef SIM_BUILD
#define LV_TICK_CUSTOM            1
#else
#define LV_TICK_CUSTOM 0
#endif

#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE "stm32l4xx_hal.h"
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR (HAL_GetTick())
#endif

#define LV_DPI_DEF 130

/* Feature configuration */
#define LV_USE_LOG         0
#define LV_USE_ASSERT_NULL          1
#define LV_USE_ASSERT_MALLOC        1
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0

/* Fonts */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Widgets */
#define LV_USE_ARC        0
#define LV_USE_BAR        1
#define LV_USE_BTN        1
#define LV_USE_BTNMATRIX  0
#define LV_USE_CANVAS     0
#define LV_USE_CHECKBOX   0
#define LV_USE_DROPDOWN   0
#define LV_USE_IMG        1
#define LV_USE_LABEL      1
#define LV_USE_LINE       1
#define LV_USE_ROLLER     0
#define LV_USE_SLIDER     0
#define LV_USE_SWITCH     0
#define LV_USE_TEXTAREA   0
#define LV_USE_TABLE      0

/* Extra widgets */
#define LV_USE_CHART      1
#define LV_USE_CALENDAR   0
#define LV_USE_COLORWHEEL 0
#define LV_USE_IMGBTN     0
#define LV_USE_KEYBOARD   0
#define LV_USE_LED        0
#define LV_USE_LIST       0
#define LV_USE_MENU       0
#define LV_USE_METER      0
#define LV_USE_MSGBOX     0
#define LV_USE_SPAN       0
#define LV_USE_SPINBOX    0
#define LV_USE_SPINNER    0
#define LV_USE_TABVIEW    0
#define LV_USE_TILEVIEW   0
#define LV_USE_WIN        0

/* Themes */
#define LV_USE_THEME_DEFAULT 1
#if LV_USE_THEME_DEFAULT
    #define LV_THEME_DEFAULT_DARK 1
    #define LV_THEME_DEFAULT_GROW 0
    #define LV_THEME_DEFAULT_TRANSITION_TIME 40
#endif

/* Layouts */
#define LV_USE_FLEX 1
#define LV_USE_GRID 0

#endif /* LV_CONF_H */

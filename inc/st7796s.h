#ifndef ST7796S_H
#define ST7796S_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

/* Landscape 480x320 (MADCTL = 0x28) */
#define ST7796S_WIDTH   480U
#define ST7796S_HEIGHT  320U

/* Control pins (SPI1 SCK=PA5, MISO=PA6, MOSI=PA7, CS=PB6) */
#define ST7796S_CS_PORT     GPIOB
#define ST7796S_CS_PIN      GPIO_PIN_6   /* Nucleo D10 */

#define ST7796S_DC_PORT     GPIOC
#define ST7796S_DC_PIN      GPIO_PIN_7   /* Nucleo D9  */

#define ST7796S_RST_PORT    GPIOA
#define ST7796S_RST_PIN     GPIO_PIN_9   /* Nucleo D8  */

/* Common 16-bit RGB565 colors */
#define COLOR_BLACK     0x0000U
#define COLOR_WHITE     0xFFFFU
#define COLOR_RED       0xF800U
#define COLOR_GREEN     0x07E0U
#define COLOR_BLUE      0x001FU
#define COLOR_YELLOW    0xFFE0U
#define COLOR_CYAN      0x07FFU
#define COLOR_MAGENTA   0xF81FU

void ST7796S_Init(SPI_HandleTypeDef *hspi);
void ST7796S_FillScreen(uint16_t rgb565);
void ST7796S_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
void ST7796S_Flush(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *pixels);

#endif /* ST7796S_H */

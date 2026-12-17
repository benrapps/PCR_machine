#ifndef ILI9486_H
#define ILI9486_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

/* Set to 1 for Waveshare boards with 16-bit SPI shift registers (74HC4094),
 * or 0 for native 8-bit 4-wire SPI ILI9486 modules. */
#define ILI9486_WAVESHARE_16BIT  0

/* Landscape 480x320 (MADCTL = 0x28) */
#define ILI9486_WIDTH   480U
#define ILI9486_HEIGHT  320U

/* Control pins (SPI1 SCK=PA5, MISO=PA6, MOSI=PA7, CS=PB6) */
#define ILI9486_CS_PORT     GPIOB
#define ILI9486_CS_PIN      GPIO_PIN_6   /* Nucleo D10 */

#define ILI9486_DC_PORT     GPIOC
#define ILI9486_DC_PIN      GPIO_PIN_7   /* Nucleo D9  */

#define ILI9486_RST_PORT    GPIOA
#define ILI9486_RST_PIN     GPIO_PIN_9   /* Nucleo D8  */

/* Common 24-bit RGB888 colors (top 6 bits of each channel used by RGB666) */
#define COLOR_BLACK     0x000000UL
#define COLOR_WHITE     0xFFFFFFUL
#define COLOR_RED       0xFF0000UL
#define COLOR_GREEN     0x00FF00UL
#define COLOR_BLUE      0x0000FFUL
#define COLOR_YELLOW    0xFFFF00UL
#define COLOR_CYAN      0x00FFFFUL
#define COLOR_MAGENTA   0xFF00FFUL

void ILI9486_Init(SPI_HandleTypeDef *hspi);
void ILI9486_FillScreen(uint32_t rgb888);
void ILI9486_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t rgb888);

#endif /* ILI9486_H */

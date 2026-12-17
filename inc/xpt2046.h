#ifndef XPT2046_H
#define XPT2046_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

/* Touch Chip Select pin (shares SPI1 SCK=PA5, MISO=PA6, MOSI=PA7 with LCD) */
#define XPT2046_CS_PORT     GPIOB
#define XPT2046_CS_PIN      GPIO_PIN_5   /* Nucleo D4 */

void XPT2046_Init(SPI_HandleTypeDef *hspi);
uint8_t XPT2046_ReadRaw(uint16_t *x, uint16_t *y, uint16_t *z1);
uint8_t XPT2046_GetTouch(uint16_t width, uint16_t height, uint16_t *sx, uint16_t *sy);

#endif /* XPT2046_H */

#include "xpt2046.h"

#define XPT2046_CMD_X   0xD0U
#define XPT2046_CMD_Y   0x90U
#define XPT2046_CMD_Z1  0xB0U

#define XPT2046_Z_THRESHOLD  200U
#define XPT2046_RAW_MIN      200U
#define XPT2046_RAW_MAX      3900U

static SPI_HandleTypeDef *touch_spi = NULL;

static inline void tcs_low(void) {
    HAL_GPIO_WritePin(XPT2046_CS_PORT, XPT2046_CS_PIN, GPIO_PIN_RESET);
}

static inline void tcs_high(void) {
    HAL_GPIO_WritePin(XPT2046_CS_PORT, XPT2046_CS_PIN, GPIO_PIN_SET);
}

static uint32_t spi_set_prescaler(uint32_t prescaler) {
    uint32_t old_br = touch_spi->Instance->CR1 & SPI_CR1_BR;
    CLEAR_BIT(touch_spi->Instance->CR1, SPI_CR1_SPE);
    MODIFY_REG(touch_spi->Instance->CR1, SPI_CR1_BR, prescaler);
    SET_BIT(touch_spi->Instance->CR1, SPI_CR1_SPE);
    return old_br;
}

static uint16_t read_channel(uint8_t cmd) {
    uint8_t tx[3] = {cmd, 0x00U, 0x00U};
    uint8_t rx[3] = {0U, 0U, 0U};

    tcs_low();
    HAL_SPI_TransmitReceive(touch_spi, tx, rx, 3, HAL_MAX_DELAY);
    tcs_high();

    return (uint16_t)(((uint16_t)rx[1] << 8) | rx[2]) >> 3;
}

void XPT2046_Init(SPI_HandleTypeDef *hspi) {
    touch_spi = hspi;

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = XPT2046_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(XPT2046_CS_PORT, &GPIO_InitStruct);
    tcs_high();
}

uint8_t XPT2046_ReadRaw(uint16_t *x, uint16_t *y, uint16_t *z1) {
    /* XPT2046 max SCK is ~2 MHz; drop to 1.25 MHz (80 MHz / 64) for touch reads */
    uint32_t old_br = spi_set_prescaler(SPI_BAUDRATEPRESCALER_64);

    uint16_t z = read_channel(XPT2046_CMD_Z1);
    if (z < XPT2046_Z_THRESHOLD || z >= 4095U) {
        spi_set_prescaler(old_br);
        if (z1 != NULL) {
            *z1 = z;
        }
        return 0U;
    }

    uint32_t sum_x = 0U;
    uint32_t sum_y = 0U;
    const uint8_t samples = 4U;

    for (uint8_t i = 0U; i < samples; i++) {
        sum_x += read_channel(XPT2046_CMD_X);
        sum_y += read_channel(XPT2046_CMD_Y);
    }

    spi_set_prescaler(old_br);

    uint16_t avg_x = (uint16_t)(sum_x / samples);
    uint16_t avg_y = (uint16_t)(sum_y / samples);

    if (avg_x == 0U || avg_x >= 4095U || avg_y == 0U || avg_y >= 4095U) {
        return 0U;
    }

    if (x != NULL) {
        *x = avg_x;
    }
    if (y != NULL) {
        *y = avg_y;
    }
    if (z1 != NULL) {
        *z1 = z;
    }
    return 1U;
}

static uint16_t map_coord(uint16_t raw, uint16_t out_max) {
    if (raw <= XPT2046_RAW_MIN) {
        return 0U;
    }
    if (raw >= XPT2046_RAW_MAX) {
        return out_max - 1U;
    }
    return (uint16_t)(((uint32_t)(raw - XPT2046_RAW_MIN) * (out_max - 1U)) /
                      (XPT2046_RAW_MAX - XPT2046_RAW_MIN));
}

uint8_t XPT2046_GetTouch(uint16_t width, uint16_t height, uint16_t *sx, uint16_t *sy) {
    uint16_t rx = 0U;
    uint16_t ry = 0U;
    if (!XPT2046_ReadRaw(&rx, &ry, NULL)) {
        return 0U;
    }

    /* Landscape 480x320 (MADCTL = 0xE8): invert both X and Y */
    *sx = map_coord(ry, width);
    *sy = map_coord(rx, height);
    return 1U;
}

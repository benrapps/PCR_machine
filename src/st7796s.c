#include "st7796s.h"

#define PIXEL_CHUNK_COUNT 256U

static SPI_HandleTypeDef *lcd_spi = NULL;

static inline void cs_low(void) {
    HAL_GPIO_WritePin(ST7796S_CS_PORT, ST7796S_CS_PIN, GPIO_PIN_RESET);
}

static inline void cs_high(void) {
    HAL_GPIO_WritePin(ST7796S_CS_PORT, ST7796S_CS_PIN, GPIO_PIN_SET);
}

static inline void dc_cmd(void) {
    HAL_GPIO_WritePin(ST7796S_DC_PORT, ST7796S_DC_PIN, GPIO_PIN_RESET);
}

static inline void dc_data(void) {
    HAL_GPIO_WritePin(ST7796S_DC_PORT, ST7796S_DC_PIN, GPIO_PIN_SET);
}

static void write_cmd(uint8_t cmd) {
    dc_cmd();
    cs_low();
    HAL_SPI_Transmit(lcd_spi, &cmd, 1, HAL_MAX_DELAY);
    cs_high();
}

static void write_data(const uint8_t *data, uint16_t len) {
    if (len == 0U) {
        return;
    }
    dc_data();
    cs_low();
    HAL_SPI_Transmit(lcd_spi, (uint8_t *)data, len, HAL_MAX_DELAY);
    cs_high();
}

static void write_cmd_u8(uint8_t cmd, uint8_t val) {
    write_cmd(cmd);
    write_data(&val, 1);
}

static void write_cmd_data(uint8_t cmd, const uint8_t *data, uint16_t len) {
    write_cmd(cmd);
    write_data(data, len);
}

static void set_addr_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t caset[4] = {
        (uint8_t)(x0 >> 8), (uint8_t)(x0 & 0xFFU),
        (uint8_t)(x1 >> 8), (uint8_t)(x1 & 0xFFU)
    };
    uint8_t raset[4] = {
        (uint8_t)(y0 >> 8), (uint8_t)(y0 & 0xFFU),
        (uint8_t)(y1 >> 8), (uint8_t)(y1 & 0xFFU)
    };

    write_cmd_data(0x2AU, caset, 4); /* Column Address Set */
    write_cmd_data(0x2BU, raset, 4); /* Page Address Set */
    write_cmd(0x2CU);                /* Memory Write */
}

void ST7796S_Init(SPI_HandleTypeDef *hspi) {
    lcd_spi = hspi;

    /* Hardware reset pulse */
    HAL_GPIO_WritePin(ST7796S_RST_PORT, ST7796S_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(ST7796S_RST_PORT, ST7796S_RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(ST7796S_RST_PORT, ST7796S_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(120);

    /* Software reset & Sleep out */
    write_cmd(0x01U);
    HAL_Delay(120);
    write_cmd(0x11U);
    HAL_Delay(120);

    /* Unlock ST7796S Command Set 2 */
    write_cmd_u8(0xF0U, 0xC3U);
    write_cmd_u8(0xF0U, 0x96U);

    /* Memory Access Control: Landscape 480x320 (rotated 180 deg), BGR color order */
    write_cmd_u8(0x36U, 0xE8U);

    /* Interface Pixel Format: 16-bit/pixel RGB565 */
    write_cmd_u8(0x3AU, 0x55U);

    /* Display Inversion Control: 1-dot inversion */
    write_cmd_u8(0xB4U, 0x01U);

    /* Display Function Control */
    const uint8_t dfc[3] = {0x80U, 0x02U, 0x3BU};
    write_cmd_data(0xB6U, dfc, 3);

    /* Display Output Ctrl Adjust */
    const uint8_t doca[8] = {0x40U, 0x8AU, 0x00U, 0x00U, 0x29U, 0x19U, 0xA5U, 0x33U};
    write_cmd_data(0xE8U, doca, 8);

    /* Power Control 2, 3 & VCOM */
    write_cmd_u8(0xC1U, 0x06U);
    write_cmd_u8(0xC2U, 0xA7U);
    write_cmd_u8(0xC5U, 0x18U);

    /* Positive Gamma Control */
    const uint8_t pgamma[14] = {
        0xF0U, 0x09U, 0x0BU, 0x06U, 0x04U, 0x15U, 0x2FU,
        0x54U, 0x42U, 0x3CU, 0x17U, 0x14U, 0x18U, 0x1BU
    };
    write_cmd_data(0xE0U, pgamma, 14);

    /* Negative Gamma Control */
    const uint8_t ngamma[14] = {
        0xE0U, 0x09U, 0x0BU, 0x06U, 0x04U, 0x03U, 0x2BU,
        0x43U, 0x42U, 0x3BU, 0x16U, 0x14U, 0x17U, 0x1BU
    };
    write_cmd_data(0xE1U, ngamma, 14);

    /* Lock ST7796S Command Set 2 */
    write_cmd_u8(0xF0U, 0x3CU);
    write_cmd_u8(0xF0U, 0x69U);
    HAL_Delay(120);

    /* Display ON */
    write_cmd(0x29U);
    HAL_Delay(20);
}

void ST7796S_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565) {
    if (x >= ST7796S_WIDTH || y >= ST7796S_HEIGHT || w == 0U || h == 0U) {
        return;
    }
    if ((uint32_t)x + w > ST7796S_WIDTH) {
        w = ST7796S_WIDTH - x;
    }
    if ((uint32_t)y + h > ST7796S_HEIGHT) {
        h = ST7796S_HEIGHT - y;
    }

    set_addr_window(x, y, x + w - 1U, y + h - 1U);

    uint8_t hi = (uint8_t)(rgb565 >> 8);
    uint8_t lo = (uint8_t)(rgb565 & 0xFFU);

    uint8_t buf[PIXEL_CHUNK_COUNT * 2U];
    for (uint32_t i = 0; i < PIXEL_CHUNK_COUNT; i++) {
        buf[i * 2U]      = hi;
        buf[i * 2U + 1U] = lo;
    }

    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;

    dc_data();
    cs_low();
    while (total_pixels > 0U) {
        uint32_t chunk = (total_pixels > PIXEL_CHUNK_COUNT) ? PIXEL_CHUNK_COUNT : total_pixels;
        HAL_SPI_Transmit(lcd_spi, buf, (uint16_t)(chunk * 2U), HAL_MAX_DELAY);
        total_pixels -= chunk;
    }
    cs_high();
}

void ST7796S_FillScreen(uint16_t rgb565) {
    ST7796S_FillRect(0, 0, ST7796S_WIDTH, ST7796S_HEIGHT, rgb565);
}

void ST7796S_Flush(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *pixels) {
    if (x1 < x0 || y1 < y0) {
        return;
    }

    set_addr_window(x0, y0, x1, y1);

    uint32_t total_bytes = (uint32_t)(x1 - x0 + 1U) * (uint32_t)(y1 - y0 + 1U) * 2U;
    const uint8_t *ptr = (const uint8_t *)pixels;

    dc_data();
    cs_low();
    while (total_bytes > 0U) {
        uint16_t chunk = (total_bytes > 65535U) ? 65535U : (uint16_t)total_bytes;
        HAL_SPI_Transmit(lcd_spi, (uint8_t *)ptr, chunk, HAL_MAX_DELAY);
        ptr += chunk;
        total_bytes -= chunk;
    }
    cs_high();
}

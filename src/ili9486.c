#include "ili9486.h"

#define PIXEL_CHUNK_COUNT 256U

static SPI_HandleTypeDef *lcd_spi = NULL;

static inline void cs_low(void) {
    HAL_GPIO_WritePin(ILI9486_CS_PORT, ILI9486_CS_PIN, GPIO_PIN_RESET);
}

static inline void cs_high(void) {
    HAL_GPIO_WritePin(ILI9486_CS_PORT, ILI9486_CS_PIN, GPIO_PIN_SET);
}

static inline void dc_cmd(void) {
    HAL_GPIO_WritePin(ILI9486_DC_PORT, ILI9486_DC_PIN, GPIO_PIN_RESET);
}

static inline void dc_data(void) {
    HAL_GPIO_WritePin(ILI9486_DC_PORT, ILI9486_DC_PIN, GPIO_PIN_SET);
}

static void write_cmd(uint8_t cmd) {
    dc_cmd();
    cs_low();
#if ILI9486_WAVESHARE_16BIT
    uint8_t buf[2] = {0x00U, cmd};
    HAL_SPI_Transmit(lcd_spi, buf, 2, HAL_MAX_DELAY);
#else
    HAL_SPI_Transmit(lcd_spi, &cmd, 1, HAL_MAX_DELAY);
#endif
    cs_high();
}

static void write_data(const uint8_t *data, uint16_t len) {
    if (len == 0U) {
        return;
    }
    dc_data();
    cs_low();
#if ILI9486_WAVESHARE_16BIT
    for (uint16_t i = 0; i < len; i++) {
        uint8_t buf[2] = {0x00U, data[i]};
        HAL_SPI_Transmit(lcd_spi, buf, 2, HAL_MAX_DELAY);
    }
#else
    HAL_SPI_Transmit(lcd_spi, (uint8_t *)data, len, HAL_MAX_DELAY);
#endif
    cs_high();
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

void ILI9486_Init(SPI_HandleTypeDef *hspi) {
    lcd_spi = hspi;

    /* Hardware reset pulse */
    HAL_GPIO_WritePin(ILI9486_RST_PORT, ILI9486_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(ILI9486_RST_PORT, ILI9486_RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(ILI9486_RST_PORT, ILI9486_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(120);

    /* Software reset */
    write_cmd(0x01U);
    HAL_Delay(120);

    /* Sleep out */
    write_cmd(0x11U);
    HAL_Delay(120);

    /* Interface Mode Control */
    const uint8_t if_mode = 0x00U;
    write_cmd_data(0xB0U, &if_mode, 1);

    /* Interface Pixel Format:
     * 0x55 = 16-bit RGB565 (Waveshare 16-bit SPI shift-register boards)
     * 0x66 = 18-bit RGB666 (native 8-bit 4-wire SPI ILI9486) */
#if ILI9486_WAVESHARE_16BIT
    const uint8_t pix_fmt = 0x55U;
#else
    const uint8_t pix_fmt = 0x66U;
#endif
    write_cmd_data(0x3AU, &pix_fmt, 1);

    /* Memory Access Control: Landscape 480x320, BGR color order (0x28) */
    const uint8_t madctl = 0x28U;
    write_cmd_data(0x36U, &madctl, 1);

    /* Frame Rate Control */
    const uint8_t frmctr1 = 0xA0U;
    write_cmd_data(0xB1U, &frmctr1, 1);

    /* Display Inversion Control: 2-dot inversion */
    const uint8_t invctr = 0x02U;
    write_cmd_data(0xB4U, &invctr, 1);

    /* Display Function Control */
    const uint8_t dfc[3] = {0x02U, 0x02U, 0x3BU};
    write_cmd_data(0xB6U, dfc, 3);

    /* Power Control 1, 2, 3 & VCOM */
    const uint8_t pwr1[2] = {0x19U, 0x1AU};
    write_cmd_data(0xC0U, pwr1, 2);

    const uint8_t pwr2[2] = {0x45U, 0x00U};
    write_cmd_data(0xC1U, pwr2, 2);

    const uint8_t pwr3 = 0x33U;
    write_cmd_data(0xC2U, &pwr3, 1);

    const uint8_t vcom[2] = {0x00U, 0x28U};
    write_cmd_data(0xC5U, vcom, 2);

    /* Positive Gamma Control */
    const uint8_t pgamma[15] = {
        0x0FU, 0x1FU, 0x1CU, 0x0CU, 0x0FU,
        0x08U, 0x48U, 0x98U, 0x37U, 0x0AU,
        0x13U, 0x04U, 0x11U, 0x0DU, 0x00U
    };
    write_cmd_data(0xE0U, pgamma, 15);

    /* Negative Gamma Control */
    const uint8_t ngamma[15] = {
        0x0FU, 0x32U, 0x2EU, 0x0BU, 0x0DU,
        0x05U, 0x47U, 0x75U, 0x37U, 0x06U,
        0x10U, 0x03U, 0x24U, 0x20U, 0x00U
    };
    write_cmd_data(0xE1U, ngamma, 15);

    /* Sleep out & Display ON */
    write_cmd(0x11U);
    HAL_Delay(120);
    write_cmd(0x29U);
    HAL_Delay(20);
}

void ILI9486_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t rgb888) {
    if (x >= ILI9486_WIDTH || y >= ILI9486_HEIGHT || w == 0U || h == 0U) {
        return;
    }
    if ((uint32_t)x + w > ILI9486_WIDTH) {
        w = ILI9486_WIDTH - x;
    }
    if ((uint32_t)y + h > ILI9486_HEIGHT) {
        h = ILI9486_HEIGHT - y;
    }

    set_addr_window(x, y, x + w - 1U, y + h - 1U);

#if ILI9486_WAVESHARE_16BIT
    uint16_t rgb565 = (uint16_t)(((rgb888 & 0xF80000UL) >> 8) |
                                 ((rgb888 & 0x00FC00UL) >> 5) |
                                 ((rgb888 & 0x0000F8UL) >> 3));
    uint8_t hi = (uint8_t)(rgb565 >> 8);
    uint8_t lo = (uint8_t)(rgb565 & 0xFFU);

    uint8_t buf[PIXEL_CHUNK_COUNT * 2U];
    for (uint32_t i = 0; i < PIXEL_CHUNK_COUNT; i++) {
        buf[i * 2U]      = hi;
        buf[i * 2U + 1U] = lo;
    }
    const uint32_t bytes_per_pixel = 2U;
#else
    uint8_t r = (uint8_t)((rgb888 >> 16) & 0xFCU);
    uint8_t g = (uint8_t)((rgb888 >> 8) & 0xFCU);
    uint8_t b = (uint8_t)(rgb888 & 0xFCU);

    uint8_t buf[PIXEL_CHUNK_COUNT * 3U];
    for (uint32_t i = 0; i < PIXEL_CHUNK_COUNT; i++) {
        buf[i * 3U]      = r;
        buf[i * 3U + 1U] = g;
        buf[i * 3U + 2U] = b;
    }
    const uint32_t bytes_per_pixel = 3U;
#endif

    uint32_t total_pixels = (uint32_t)w * (uint32_t)h;

    dc_data();
    cs_low();
    while (total_pixels > 0U) {
        uint32_t chunk = (total_pixels > PIXEL_CHUNK_COUNT) ? PIXEL_CHUNK_COUNT : total_pixels;
        HAL_SPI_Transmit(lcd_spi, buf, (uint16_t)(chunk * bytes_per_pixel), HAL_MAX_DELAY);
        total_pixels -= chunk;
    }
    cs_high();
}

void ILI9486_FillScreen(uint32_t rgb888) {
    ILI9486_FillRect(0, 0, ILI9486_WIDTH, ILI9486_HEIGHT, rgb888);
}

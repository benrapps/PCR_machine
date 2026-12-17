#include "stm32l4xx_hal.h"
#include "st7796s.h"
#include "xpt2046.h"
#include "lvgl.h"
#include "pcr_ui.h"

#define LV_BUF_PIXELS (ST7796S_WIDTH * 16U)

SPI_HandleTypeDef hspi1;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[LV_BUF_PIXELS];

void SysTick_Handler(void) {
    HAL_IncTick();
}

static void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* 4 MHz MSI -> PLL -> 80 MHz SYSCLK (4 wait states at Range 1) */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
    RCC_OscInitStruct.MSIState = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLM = 1;
    RCC_OscInitStruct.PLL.PLLN = 40;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4);
}

static void SPI1_Init(void) {
    __HAL_RCC_SPI1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Configure CS (PB6), DC (PC7), RST (PA9) as push-pull outputs */
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    GPIO_InitStruct.Pin = ST7796S_CS_PIN;
    HAL_GPIO_Init(ST7796S_CS_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(ST7796S_CS_PORT, ST7796S_CS_PIN, GPIO_PIN_SET);

    GPIO_InitStruct.Pin = ST7796S_DC_PIN;
    HAL_GPIO_Init(ST7796S_DC_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(ST7796S_DC_PORT, ST7796S_DC_PIN, GPIO_PIN_SET);

    GPIO_InitStruct.Pin = ST7796S_RST_PIN;
    HAL_GPIO_Init(ST7796S_RST_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(ST7796S_RST_PORT, ST7796S_RST_PIN, GPIO_PIN_SET);

    /* Configure PA5 (SCK), PA6 (MISO), PA7 (MOSI) as Alternate Function 5 (SPI1) */
    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* SYSCLK = 80 MHz; Prescaler 4 -> 20 MHz SCK for ST7796S */
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    HAL_SPI_Init(&hspi1);
}

static void lv_disp_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p) {
    ST7796S_Flush((uint16_t)area->x1, (uint16_t)area->y1,
                  (uint16_t)area->x2, (uint16_t)area->y2,
                  (const uint16_t *)color_p);
    lv_disp_flush_ready(disp_drv);
}

static void lv_touch_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *data) {
    (void)indev_drv;
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    uint16_t tx = 0U;
    uint16_t ty = 0U;
    if (XPT2046_GetTouch(ST7796S_WIDTH, ST7796S_HEIGHT, &tx, &ty)) {
        last_x = (lv_coord_t)tx;
        last_y = (lv_coord_t)ty;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    SPI1_Init();

    XPT2046_Init(&hspi1);
    ST7796S_Init(&hspi1);

    lv_init();
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, LV_BUF_PIXELS);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = ST7796S_WIDTH;
    disp_drv.ver_res = ST7796S_HEIGHT;
    disp_drv.flush_cb = lv_disp_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lv_touch_read_cb;
    lv_indev_drv_register(&indev_drv);

    PCR_UI_Create();

    while (1) {
        lv_timer_handler();
        HAL_Delay(5);
    }
}

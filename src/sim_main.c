#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include "lvgl.h"
#include "pcr_ui.h"

#define SIM_HOR_RES 480
#define SIM_VER_RES 320
#define SIM_BUF_LINES 40

#define TRACE(fmt, ...) do { printf("[SIM] " fmt "\n", ##__VA_ARGS__); fflush(stdout); } while (0)

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    bool mouse_pressed;
    lv_coord_t mouse_x;
    lv_coord_t mouse_y;
    bool quit;
} sim_ctx_t;

static sim_ctx_t sim;

static void sim_pump_events(void)
{
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_QUIT:
                TRACE("SDL_QUIT received");
                sim.quit = true;
                break;
            case SDL_MOUSEMOTION:
                sim.mouse_x = (lv_coord_t)ev.motion.x;
                sim.mouse_y = (lv_coord_t)ev.motion.y;
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    sim.mouse_x = (lv_coord_t)ev.button.x;
                    sim.mouse_y = (lv_coord_t)ev.button.y;
                    sim.mouse_pressed = true;
                    TRACE("Mouse down at (%d, %d)", (int)sim.mouse_x, (int)sim.mouse_y);
                }
                break;
            case SDL_MOUSEBUTTONUP:
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    sim.mouse_x = (lv_coord_t)ev.button.x;
                    sim.mouse_y = (lv_coord_t)ev.button.y;
                    sim.mouse_pressed = false;
                    TRACE("Mouse up at (%d, %d)", (int)sim.mouse_x, (int)sim.mouse_y);
                }
                break;
            default:
                break;
        }
    }
}

static void sim_disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    int32_t x1 = area->x1;
    int32_t y1 = area->y1;
    int32_t x2 = area->x2;
    int32_t y2 = area->y2;

    if (x2 < 0 || y2 < 0 || x1 >= SIM_HOR_RES || y1 >= SIM_VER_RES) {
        TRACE("Flush skipped out-of-bounds area (%d,%d)-(%d,%d)", (int)x1, (int)y1, (int)x2, (int)y2);
        lv_disp_flush_ready(disp_drv);
        return;
    }

    int32_t w = x2 - x1 + 1;
    int32_t h = y2 - y1 + 1;
    SDL_Rect rect = { .x = x1, .y = y1, .w = w, .h = h };

    SDL_UpdateTexture(sim.texture, &rect, color_p, w * (int)sizeof(lv_color_t));
    SDL_RenderClear(sim.renderer);
    SDL_RenderCopy(sim.renderer, sim.texture, NULL, NULL);
    SDL_RenderPresent(sim.renderer);

    lv_disp_flush_ready(disp_drv);
}

static void sim_mouse_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    (void)indev_drv;
    sim_pump_events();
    data->point.x = sim.mouse_x;
    data->point.y = sim.mouse_y;
    data->state = sim.mouse_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

int main(void)
{
    TRACE("Starting SDL_Init...");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        TRACE("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    TRACE("SDL_Init OK");

    sim.window = SDL_CreateWindow(
        "STM32 LVGL Simulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SIM_HOR_RES,
        SIM_VER_RES,
        SDL_WINDOW_SHOWN
    );
    if (!sim.window) {
        TRACE("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    TRACE("SDL window created (%dx%d)", SIM_HOR_RES, SIM_VER_RES);

    sim.renderer = SDL_CreateRenderer(sim.window, -1, SDL_RENDERER_ACCELERATED);
    if (!sim.renderer) {
        TRACE("Accelerated renderer unavailable, trying software renderer...");
        sim.renderer = SDL_CreateRenderer(sim.window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!sim.renderer) {
        TRACE("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(sim.window);
        SDL_Quit();
        return 1;
    }
    TRACE("SDL renderer created");

    sim.texture = SDL_CreateTexture(
        sim.renderer,
        SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,
        SIM_HOR_RES,
        SIM_VER_RES
    );
    if (!sim.texture) {
        TRACE("SDL_CreateTexture failed: %s", SDL_GetError());
        SDL_DestroyRenderer(sim.renderer);
        SDL_DestroyWindow(sim.window);
        SDL_Quit();
        return 1;
    }
    TRACE("SDL texture created");

    TRACE("Calling lv_init()...");
    lv_init();
    TRACE("lv_init() OK");

    static lv_disp_draw_buf_t disp_buf;
    static lv_color_t buf1[SIM_HOR_RES * SIM_BUF_LINES];
    lv_disp_draw_buf_init(&disp_buf, buf1, NULL, SIM_HOR_RES * SIM_BUF_LINES);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = sim_disp_flush;
    disp_drv.hor_res = SIM_HOR_RES;
    disp_drv.ver_res = SIM_VER_RES;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = sim_mouse_read;
    lv_indev_drv_register(&indev_drv);
    TRACE("LVGL display and pointer drivers registered");

    /* Update this call if your UI init function has a different name in src/pcr_ui.c */
    TRACE("Entering pcr_ui_init()...");
    PCR_UI_Create();
    TRACE("Exited pcr_ui_init()");

    uint32_t last_tick = SDL_GetTicks();
    uint32_t loop_count = 0;

    TRACE("Entering main loop...");
    while (!sim.quit) {
        uint32_t now = SDL_GetTicks();
        uint32_t elapsed = now - last_tick;
        if (elapsed > 0) {
            lv_tick_inc(elapsed);
            last_tick = now;
        }

        if (loop_count < 10 || (loop_count % 200) == 0) {
            TRACE("Loop iter=%u elapsed=%u", (unsigned)loop_count, (unsigned)elapsed);
        }

        uint32_t sleep_ms = lv_timer_handler();

        if (loop_count < 10) {
            TRACE("After lv_timer_handler() iter=%u sleep_ms=%u", (unsigned)loop_count, (unsigned)sleep_ms);
        }

        loop_count++;

        if (sleep_ms == 0 || sleep_ms > 10) {
            sleep_ms = 5;
        }
        SDL_Delay(sleep_ms);
    }

    TRACE("Exiting main loop, cleaning up...");
    SDL_DestroyTexture(sim.texture);
    SDL_DestroyRenderer(sim.renderer);
    SDL_DestroyWindow(sim.window);
    SDL_Quit();
    TRACE("Clean exit");

    return 0;
}

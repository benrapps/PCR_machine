#ifndef PCR_UI_H
#define PCR_UI_H

#include "lvgl.h"
#include <stdint.h>

#define PCR_MAX_STEPS 8U

typedef struct {
    int16_t temp_c;
    int16_t time_s;
} pcr_step_t;

typedef struct {
    int16_t start_temp_c;
    int16_t start_time_s;
    pcr_step_t steps[PCR_MAX_STEPS];
    uint8_t step_count;
    uint8_t cycles;
    int16_t end_temp_c;
    int16_t end_time_s;
} pcr_profile_t;

void PCR_UI_Create(void);
const pcr_profile_t *PCR_UI_GetProfile(void);

#endif /* PCR_UI_H */

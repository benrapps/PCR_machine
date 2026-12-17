#include "pcr_ui.h"

typedef enum {
    TAB_START = 0,
    TAB_CYCLE,
    TAB_REPS,
    TAB_END,
    TAB_COUNT
} pcr_tab_t;

static pcr_profile_t profile = {
    .start_temp_c = 95,
    .start_time_s = 180,
    .steps = {
        {95, 30},
        {58, 30},
        {72, 60}
    },
    .step_count = 3,
    .cycles = 30,
    .end_temp_c = 72,
    .end_time_s = 300
};

static pcr_tab_t active_tab = TAB_CYCLE;
static uint8_t selected_step = 0;

/* UI object references */
static lv_obj_t *lbl_summary = NULL;
static lv_obj_t *chart = NULL;
static lv_chart_series_t *series = NULL;
static lv_obj_t *sep_line1 = NULL;
static lv_obj_t *sep_line2 = NULL;
static lv_point_t sep_pts1[2] = {{0, 0}, {0, 120}};
static lv_point_t sep_pts2[2] = {{0, 0}, {0, 120}};
static lv_obj_t *lbl_sec_start = NULL;
static lv_obj_t *lbl_sec_cycle = NULL;
static lv_obj_t *lbl_sec_end = NULL;
static lv_obj_t *tab_btns[TAB_COUNT] = {NULL};
static lv_obj_t *panel_start_end = NULL;
static lv_obj_t *panel_cycle = NULL;
static lv_obj_t *panel_reps = NULL;

/* Start / End editor labels */
static lv_obj_t *lbl_se_temp = NULL;
static lv_obj_t *lbl_se_time = NULL;

/* Cycle editor labels */
static lv_obj_t *lbl_cyc_idx = NULL;
static lv_obj_t *lbl_cyc_temp = NULL;
static lv_obj_t *lbl_cyc_time = NULL;

/* Reps editor labels */
static lv_obj_t *lbl_reps_val = NULL;
static lv_obj_t *lbl_reps_info = NULL;

static int16_t clamp_i16(int16_t v, int16_t lo, int16_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static uint32_t calc_total_seconds(void) {
    uint32_t cycle_s = 0;
    for (uint8_t i = 0; i < profile.step_count; i++) {
        cycle_s += (uint32_t)profile.steps[i].time_s;
    }
    return (uint32_t)profile.start_time_s +
           (uint32_t)profile.cycles * cycle_s +
           (uint32_t)profile.end_time_s;
}

#define CHART_POINTS      100U
#define EDGE_STAGE_POINTS 8U

static void refresh_chart(void) {
    uint16_t start_pts = (profile.start_time_s > 0) ? EDGE_STAGE_POINTS : 0U;
    uint16_t end_pts   = (profile.end_time_s > 0) ? EDGE_STAGE_POINTS : 0U;
    uint16_t cycle_budget = (uint16_t)(CHART_POINTS - start_pts - end_pts);

    uint16_t step_pts[PCR_MAX_STEPS];
    uint32_t cycle_t = 0;
    uint16_t min_cyc_pts = (uint16_t)(profile.step_count * 2U);

    for (uint8_t i = 0; i < profile.step_count; i++) {
        cycle_t += (uint32_t)profile.steps[i].time_s;
        step_pts[i] = 2U;
    }

    uint16_t extra_pts = (cycle_budget > min_cyc_pts) ? (cycle_budget - min_cyc_pts) : 0U;
    uint16_t used_pts = min_cyc_pts;
    uint8_t max_idx = 0U;

    if (cycle_t > 0U) {
        for (uint8_t i = 0; i < profile.step_count; i++) {
            uint16_t add = (uint16_t)(((uint32_t)profile.steps[i].time_s * extra_pts) / cycle_t);
            step_pts[i] += add;
            used_pts += add;
            if (profile.steps[i].time_s >= profile.steps[max_idx].time_s) {
                max_idx = i;
            }
        }
    }
    if (used_pts < cycle_budget) {
        step_pts[max_idx] += (cycle_budget - used_pts);
    }

    lv_chart_set_point_count(chart, CHART_POINTS);

    uint16_t pt = 0;
    for (uint16_t k = 0; k < start_pts && pt < CHART_POINTS; k++) {
        lv_chart_set_value_by_id(chart, series, pt++, profile.start_temp_c);
    }
    uint16_t start_end_pt = pt;

    for (uint8_t i = 0; i < profile.step_count; i++) {
        for (uint16_t k = 0; k < step_pts[i] && pt < CHART_POINTS; k++) {
            lv_chart_set_value_by_id(chart, series, pt++, profile.steps[i].temp_c);
        }
    }
    uint16_t cycle_end_pt = pt;

    for (uint16_t k = 0; k < end_pts && pt < CHART_POINTS; k++) {
        lv_chart_set_value_by_id(chart, series, pt++, profile.end_temp_c);
    }

    lv_chart_refresh(chart);
    lv_obj_update_layout(chart);

    const lv_coord_t chart_x = 44;
    const lv_coord_t chart_y = 36;
    lv_coord_t x_sep1 = chart_x + 6;
    lv_coord_t x_sep2 = chart_x + 418;

    if (start_end_pt > 0U && start_end_pt < CHART_POINTS) {
        lv_point_t p_a, p_b;
        lv_chart_get_point_pos_by_id(chart, series, start_end_pt - 1U, &p_a);
        lv_chart_get_point_pos_by_id(chart, series, start_end_pt, &p_b);
        x_sep1 = chart_x + (p_a.x + p_b.x) / 2;
        lv_obj_set_pos(sep_line1, x_sep1, chart_y + 4);
        lv_obj_clear_flag(sep_line1, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(lbl_sec_start, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_pos(lbl_sec_start, (chart_x + 6 + x_sep1) / 2 - 14, chart_y + 4);
    } else {
        lv_obj_add_flag(sep_line1, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(lbl_sec_start, LV_OBJ_FLAG_HIDDEN);
    }

    if (cycle_end_pt > start_end_pt && cycle_end_pt < CHART_POINTS) {
        lv_point_t p_a, p_b;
        lv_chart_get_point_pos_by_id(chart, series, cycle_end_pt - 1U, &p_a);
        lv_chart_get_point_pos_by_id(chart, series, cycle_end_pt, &p_b);
        x_sep2 = chart_x + (p_a.x + p_b.x) / 2;
        lv_obj_set_pos(sep_line2, x_sep2, chart_y + 4);
        lv_obj_clear_flag(sep_line2, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(lbl_sec_end, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_pos(lbl_sec_end, (x_sep2 + chart_x + 418) / 2 - 10, chart_y + 4);
    } else {
        lv_obj_add_flag(sep_line2, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(lbl_sec_end, LV_OBJ_FLAG_HIDDEN);
    }

    lv_label_set_text_fmt(lbl_sec_cycle, "Cycle (%ux)", profile.cycles);
    lv_obj_set_pos(lbl_sec_cycle, (x_sep1 + x_sep2) / 2 - 28, chart_y + 4);
}

static void refresh_ui(void) {
    uint32_t total_s = calc_total_seconds();
    uint32_t mins = total_s / 60U;
    uint32_t secs = total_s % 60U;

    lv_label_set_text_fmt(lbl_summary, "%ux | %u steps | %um %02us",
                          profile.cycles, profile.step_count,
                          (unsigned int)mins, (unsigned int)secs);

    for (uint8_t i = 0; i < TAB_COUNT; i++) {
        if (i == (uint8_t)active_tab) {
            lv_obj_set_style_bg_color(tab_btns[i], lv_palette_main(LV_PALETTE_BLUE), 0);
        } else {
            lv_obj_set_style_bg_color(tab_btns[i], lv_palette_darken(LV_PALETTE_GREY, 3), 0);
        }
    }

    lv_obj_add_flag(panel_start_end, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(panel_cycle, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(panel_reps, LV_OBJ_FLAG_HIDDEN);

    if (active_tab == TAB_START) {
        lv_obj_clear_flag(panel_start_end, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text_fmt(lbl_se_temp, "Start Temp: %d C", profile.start_temp_c);
        lv_label_set_text_fmt(lbl_se_time, "Start Time: %d s", profile.start_time_s);
    } else if (active_tab == TAB_END) {
        lv_obj_clear_flag(panel_start_end, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text_fmt(lbl_se_temp, "End Temp: %d C", profile.end_temp_c);
        lv_label_set_text_fmt(lbl_se_time, "End Time: %d s", profile.end_time_s);
    } else if (active_tab == TAB_CYCLE) {
        lv_obj_clear_flag(panel_cycle, LV_OBJ_FLAG_HIDDEN);
        if (selected_step >= profile.step_count) {
            selected_step = profile.step_count - 1U;
        }
        lv_label_set_text_fmt(lbl_cyc_idx, "Step %u/%u", selected_step + 1U, profile.step_count);
        lv_label_set_text_fmt(lbl_cyc_temp, "%d C", profile.steps[selected_step].temp_c);
        lv_label_set_text_fmt(lbl_cyc_time, "%d s", profile.steps[selected_step].time_s);
    } else {
        lv_obj_clear_flag(panel_reps, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text_fmt(lbl_reps_val, "Repeats: %u x", profile.cycles);
        uint32_t cyc_s = 0;
        for (uint8_t i = 0; i < profile.step_count; i++) {
            cyc_s += (uint32_t)profile.steps[i].time_s;
        }
        lv_label_set_text_fmt(lbl_reps_info, "1 cycle = %us   |   Total = %um %02us",
                              (unsigned int)cyc_s, (unsigned int)mins, (unsigned int)secs);
    }

    refresh_chart();
}

static lv_obj_t *make_btn(lv_obj_t *parent, const char *text,
                          lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h,
                          lv_event_cb_t cb, intptr_t user_val) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, (void *)user_val);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_center(lbl);
    return btn;
}

static void on_tab_click(lv_event_t *e) {
    active_tab = (pcr_tab_t)(intptr_t)lv_event_get_user_data(e);
    refresh_ui();
}

static void on_se_temp_adj(lv_event_t *e) {
    int16_t delta = (int16_t)(intptr_t)lv_event_get_user_data(e);
    if (active_tab == TAB_START) {
        profile.start_temp_c = clamp_i16(profile.start_temp_c + delta, 20, 105);
    } else {
        profile.end_temp_c = clamp_i16(profile.end_temp_c + delta, 4, 105);
    }
    refresh_ui();
}

static void on_se_time_adj(lv_event_t *e) {
    int16_t delta = (int16_t)(intptr_t)lv_event_get_user_data(e);
    if (active_tab == TAB_START) {
        profile.start_time_s = clamp_i16(profile.start_time_s + delta, 0, 1800);
    } else {
        profile.end_time_s = clamp_i16(profile.end_time_s + delta, 0, 3600);
    }
    refresh_ui();
}

static void on_cyc_nav(lv_event_t *e) {
    intptr_t act = (intptr_t)lv_event_get_user_data(e);
    if (act == -1 && selected_step > 0U) {
        selected_step--;
    } else if (act == 1 && selected_step + 1U < profile.step_count) {
        selected_step++;
    } else if (act == 2 && profile.step_count < PCR_MAX_STEPS) {
        pcr_step_t *prev = &profile.steps[profile.step_count - 1U];
        profile.steps[profile.step_count].temp_c = prev->temp_c;
        profile.steps[profile.step_count].time_s = prev->time_s;
        selected_step = profile.step_count;
        profile.step_count++;
    } else if (act == -2 && profile.step_count > 1U) {
        for (uint8_t i = selected_step; i + 1U < profile.step_count; i++) {
            profile.steps[i] = profile.steps[i + 1U];
        }
        profile.step_count--;
        if (selected_step >= profile.step_count) {
            selected_step = profile.step_count - 1U;
        }
    }
    refresh_ui();
}

static void on_cyc_temp_adj(lv_event_t *e) {
    int16_t delta = (int16_t)(intptr_t)lv_event_get_user_data(e);
    profile.steps[selected_step].temp_c =
        clamp_i16(profile.steps[selected_step].temp_c + delta, 4, 105);
    refresh_ui();
}

static void on_cyc_time_adj(lv_event_t *e) {
    int16_t delta = (int16_t)(intptr_t)lv_event_get_user_data(e);
    profile.steps[selected_step].time_s =
        clamp_i16(profile.steps[selected_step].time_s + delta, 5, 600);
    refresh_ui();
}

static void on_reps_adj(lv_event_t *e) {
    int16_t delta = (int16_t)(intptr_t)lv_event_get_user_data(e);
    int16_t next = clamp_i16((int16_t)profile.cycles + delta, 1, 99);
    profile.cycles = (uint8_t)next;
    refresh_ui();
}

void PCR_UI_Create(void) {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* Header row (inset 12 px from top edge for reliable touch) */
    lv_obj_t *lbl_title = lv_label_create(scr);
    lv_label_set_text(lbl_title, "PCR Thermocycle");
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(lbl_title, 12, 12);

    lbl_summary = lv_label_create(scr);
    lv_obj_set_style_text_color(lbl_summary, lv_palette_lighten(LV_PALETTE_CYAN, 2), 0);
    lv_obj_align(lbl_summary, LV_ALIGN_TOP_RIGHT, -12, 14);

    /* Y-axis labels */
    static const char *y_ticks[3] = {"100C", "50C", "0C"};
    const lv_coord_t y_pos[3] = {36, 94, 152};
    for (uint8_t i = 0; i < 3; i++) {
        lv_obj_t *yt = lv_label_create(scr);
        lv_label_set_text(yt, y_ticks[i]);
        lv_obj_set_style_text_font(yt, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(yt, lv_palette_lighten(LV_PALETTE_GREY, 1), 0);
        lv_obj_set_pos(yt, 6, y_pos[i]);
    }

    /* Thermocycle Chart */
    chart = lv_chart_create(scr);
    lv_obj_set_pos(chart, 44, 36);
    lv_obj_set_size(chart, 424, 128);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 110);
    lv_chart_set_div_line_count(chart, 5, 6);
    lv_obj_set_style_pad_left(chart, 6, 0);
    lv_obj_set_style_pad_right(chart, 6, 0);
    lv_obj_set_style_line_width(chart, 3, LV_PART_ITEMS);
    lv_obj_set_style_width(chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_height(chart, 0, LV_PART_INDICATOR);

    series = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_ORANGE),
                                 LV_CHART_AXIS_PRIMARY_Y);

    /* Vertical separator lines between Start | Cycle | End */
    sep_line1 = lv_line_create(scr);
    lv_line_set_points(sep_line1, sep_pts1, 2);
    lv_obj_set_style_line_color(sep_line1, lv_palette_main(LV_PALETTE_CYAN), 0);
    lv_obj_set_style_line_width(sep_line1, 2, 0);
    lv_obj_set_style_line_dash_width(sep_line1, 5, 0);
    lv_obj_set_style_line_dash_gap(sep_line1, 4, 0);

    sep_line2 = lv_line_create(scr);
    lv_line_set_points(sep_line2, sep_pts2, 2);
    lv_obj_set_style_line_color(sep_line2, lv_palette_main(LV_PALETTE_CYAN), 0);
    lv_obj_set_style_line_width(sep_line2, 2, 0);
    lv_obj_set_style_line_dash_width(sep_line2, 5, 0);
    lv_obj_set_style_line_dash_gap(sep_line2, 4, 0);

    /* Section labels at top of chart */
    lbl_sec_start = lv_label_create(scr);
    lv_label_set_text(lbl_sec_start, "Start");
    lv_obj_set_style_text_font(lbl_sec_start, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_sec_start, lv_palette_lighten(LV_PALETTE_CYAN, 2), 0);

    lbl_sec_cycle = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_sec_cycle, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_sec_cycle, lv_palette_lighten(LV_PALETTE_ORANGE, 2), 0);

    lbl_sec_end = lv_label_create(scr);
    lv_label_set_text(lbl_sec_end, "End");
    lv_obj_set_style_text_font(lbl_sec_end, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_sec_end, lv_palette_lighten(LV_PALETTE_CYAN, 2), 0);

    /* 4 Stage Tabs */
    static const char *tab_names[TAB_COUNT] = {"Start", "Cycle", "Reps", "End"};
    const lv_coord_t tab_w = 108;
    for (uint8_t i = 0; i < TAB_COUNT; i++) {
        tab_btns[i] = make_btn(scr, tab_names[i],
                               (lv_coord_t)(12 + i * (tab_w + 8)), 172, tab_w, 34,
                               on_tab_click, (intptr_t)i);
    }

    /* Editor container (inset >= 14 px from bottom edge) */
    lv_obj_t *editor = lv_obj_create(scr);
    lv_obj_set_pos(editor, 12, 212);
    lv_obj_set_size(editor, 456, 94);
    lv_obj_set_style_pad_all(editor, 0, 0);
    lv_obj_clear_flag(editor, LV_OBJ_FLAG_SCROLLABLE);

    /* 1) Start / End Panel */
    panel_start_end = lv_obj_create(editor);
    lv_obj_set_size(panel_start_end, 456, 94);
    lv_obj_set_style_border_width(panel_start_end, 0, 0);
    lv_obj_set_style_bg_opa(panel_start_end, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(panel_start_end, 0, 0);
    lv_obj_clear_flag(panel_start_end, LV_OBJ_FLAG_SCROLLABLE);

    lbl_se_temp = lv_label_create(panel_start_end);
    lv_obj_set_pos(lbl_se_temp, 12, 16);
    make_btn(panel_start_end, "-5", 204, 6, 56, 36, on_se_temp_adj, -5);
    make_btn(panel_start_end, "-1", 266, 6, 56, 36, on_se_temp_adj, -1);
    make_btn(panel_start_end, "+1", 328, 6, 56, 36, on_se_temp_adj, 1);
    make_btn(panel_start_end, "+5", 390, 6, 56, 36, on_se_temp_adj, 5);

    lbl_se_time = lv_label_create(panel_start_end);
    lv_obj_set_pos(lbl_se_time, 12, 58);
    make_btn(panel_start_end, "-60", 204, 48, 56, 36, on_se_time_adj, -60);
    make_btn(panel_start_end, "-10", 266, 48, 56, 36, on_se_time_adj, -10);
    make_btn(panel_start_end, "+10", 328, 48, 56, 36, on_se_time_adj, 10);
    make_btn(panel_start_end, "+60", 390, 48, 56, 36, on_se_time_adj, 60);

    /* 2) Cycle Steps Panel */
    panel_cycle = lv_obj_create(editor);
    lv_obj_set_size(panel_cycle, 456, 94);
    lv_obj_set_style_border_width(panel_cycle, 0, 0);
    lv_obj_set_style_bg_opa(panel_cycle, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(panel_cycle, 0, 0);
    lv_obj_clear_flag(panel_cycle, LV_OBJ_FLAG_SCROLLABLE);

    make_btn(panel_cycle, "<", 10, 6, 44, 36, on_cyc_nav, -1);
    lbl_cyc_idx = lv_label_create(panel_cycle);
    lv_obj_set_pos(lbl_cyc_idx, 64, 15);
    make_btn(panel_cycle, ">", 150, 6, 44, 36, on_cyc_nav, 1);
    lv_obj_t *btn_add = make_btn(panel_cycle, "+ Add", 244, 6, 96, 36, on_cyc_nav, 2);
    lv_obj_set_style_bg_color(btn_add, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_t *btn_del = make_btn(panel_cycle, "- Del", 348, 6, 96, 36, on_cyc_nav, -2);
    lv_obj_set_style_bg_color(btn_del, lv_palette_main(LV_PALETTE_RED), 0);

    lbl_cyc_temp = lv_label_create(panel_cycle);
    lv_obj_set_pos(lbl_cyc_temp, 10, 58);
    make_btn(panel_cycle, "-5", 66, 48, 44, 36, on_cyc_temp_adj, -5);
    make_btn(panel_cycle, "-1", 114, 48, 44, 36, on_cyc_temp_adj, -1);
    make_btn(panel_cycle, "+1", 162, 48, 44, 36, on_cyc_temp_adj, 1);
    make_btn(panel_cycle, "+5", 210, 48, 44, 36, on_cyc_temp_adj, 5);

    lbl_cyc_time = lv_label_create(panel_cycle);
    lv_obj_set_pos(lbl_cyc_time, 276, 58);
    make_btn(panel_cycle, "-10", 336, 48, 52, 36, on_cyc_time_adj, -10);
    make_btn(panel_cycle, "+10", 392, 48, 52, 36, on_cyc_time_adj, 10);

    /* 3) Cycle Repeats Panel */
    panel_reps = lv_obj_create(editor);
    lv_obj_set_size(panel_reps, 456, 94);
    lv_obj_set_style_border_width(panel_reps, 0, 0);
    lv_obj_set_style_bg_opa(panel_reps, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(panel_reps, 0, 0);
    lv_obj_clear_flag(panel_reps, LV_OBJ_FLAG_SCROLLABLE);

    lbl_reps_val = lv_label_create(panel_reps);
    lv_obj_set_pos(lbl_reps_val, 12, 18);
    make_btn(panel_reps, "-10", 204, 8, 56, 38, on_reps_adj, -10);
    make_btn(panel_reps, "-1",  266, 8, 56, 38, on_reps_adj, -1);
    make_btn(panel_reps, "+1",  328, 8, 56, 38, on_reps_adj, 1);
    make_btn(panel_reps, "+10", 390, 8, 56, 38, on_reps_adj, 10);

    lbl_reps_info = lv_label_create(panel_reps);
    lv_obj_set_pos(lbl_reps_info, 12, 60);
    lv_obj_set_style_text_color(lbl_reps_info, lv_palette_lighten(LV_PALETTE_GREY, 2), 0);

    refresh_ui();
}

const pcr_profile_t *PCR_UI_GetProfile(void) {
    return &profile;
}

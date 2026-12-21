/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>

#define CYBERCAT_ENERGY_BARS 10

struct zmk_widget_cybercat {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_obj_t *img;
    lv_obj_t *bar_segs[CYBERCAT_ENERGY_BARS];
    lv_timer_t *timer;
    const lv_img_dsc_t *current_frame;
    int64_t key_times[8];
    int64_t last_key_ms;
    uint32_t idle_ticks;
    uint8_t key_idx;
    uint8_t energy_level;
    bool paw_toggle;
};

int zmk_widget_cybercat_init(struct zmk_widget_cybercat *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_cybercat_obj(struct zmk_widget_cybercat *widget);

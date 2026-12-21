/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>

/* Polarity for SSD1306 configured with `inversion-on`:
 * LVGL white (bit 0) -> dark (off) OLED pixel
 * LVGL black (bit 1) -> lit (glowing) OLED pixel
 */
#define CYBER_BG() lv_color_white()
#define CYBER_FG() lv_color_black()

lv_obj_t *zmk_display_status_screen(void);

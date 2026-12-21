/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include "custom_status_screen.h"
#include "widgets/battery_status.h"
#include "widgets/cybercat.h"
#include "widgets/hid_indicators.h"
#include "widgets/layer_status.h"
#include "widgets/modifiers.h"
#include "widgets/output_status.h"

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static struct zmk_widget_output_status output_status_widget;
static struct zmk_widget_layer_status layer_status_widget;
static struct zmk_widget_cybercat cybercat_widget;
static struct zmk_widget_modifiers modifiers_widget;

#if IS_ENABLED(CONFIG_ZMK_BATTERY)
static struct zmk_widget_dongle_battery_status dongle_battery_status_widget;
#endif

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
static struct zmk_widget_hid_indicators hid_indicators_widget;
#endif

static lv_style_t global_style;

static lv_obj_t *create_hud_bar(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                                lv_coord_t h) {
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, w, h);
    lv_obj_set_pos(bar, x, y);
    lv_obj_set_style_bg_color(bar, CYBER_FG(), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    return bar;
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_style_init(&global_style);
    lv_style_set_bg_color(&global_style, CYBER_BG());
    lv_style_set_bg_opa(&global_style, LV_OPA_COVER);
    lv_style_set_text_color(&global_style, CYBER_FG());
    lv_style_set_text_font(&global_style, &lv_font_unscii_8);
    lv_style_set_text_letter_space(&global_style, 0);
    lv_style_set_text_line_space(&global_style, 0);
    lv_obj_add_style(screen, &global_style, LV_PART_MAIN);

    /* Top bar: output transport (left) + active layer banner (right) */
    zmk_widget_output_status_init(&output_status_widget, screen);
    lv_obj_set_pos(zmk_widget_output_status_obj(&output_status_widget), 1, 0);

    zmk_widget_layer_status_init(&layer_status_widget, screen);
    lv_obj_align(zmk_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_TOP_RIGHT, -1, 0);

    /* Crisp cyberpunk HUD dividers */
    create_hud_bar(screen, 0, 11, 128, 1);
    create_hud_bar(screen, 67, 12, 1, 52);

    /* Left pane: CyberCat 64x42 sprite + 64x7 energy bar */
    zmk_widget_cybercat_init(&cybercat_widget, screen);
    lv_obj_set_pos(zmk_widget_cybercat_obj(&cybercat_widget), 1, 13);

    /* Right pane: batteries, modifiers, HID lock indicator */
#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
    zmk_widget_dongle_battery_status_init(&dongle_battery_status_widget, screen);
    lv_obj_set_pos(zmk_widget_dongle_battery_status_obj(&dongle_battery_status_widget), 70, 13);
#endif
    zmk_widget_modifiers_init(&modifiers_widget, screen);
    lv_obj_set_pos(zmk_widget_modifiers_obj(&modifiers_widget), 70, 40);
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    zmk_widget_hid_indicators_init(&hid_indicators_widget, screen);
    lv_obj_set_pos(zmk_widget_hid_indicators_obj(&hid_indicators_widget), 70, 55);
#endif
#else
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
    zmk_widget_dongle_battery_status_init(&dongle_battery_status_widget, screen);
    lv_obj_set_pos(zmk_widget_dongle_battery_status_obj(&dongle_battery_status_widget), 70, 14);
#endif
    create_hud_bar(screen, 70, 36, 56, 1);

    zmk_widget_modifiers_init(&modifiers_widget, screen);
    lv_obj_set_pos(zmk_widget_modifiers_obj(&modifiers_widget), 70, 39);

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    zmk_widget_hid_indicators_init(&hid_indicators_widget, screen);
    lv_obj_set_pos(zmk_widget_hid_indicators_obj(&hid_indicators_widget), 70, 54);
#endif
#endif

    return screen;
}

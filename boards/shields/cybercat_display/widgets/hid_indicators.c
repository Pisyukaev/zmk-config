/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/hid_indicators_changed.h>

#include "../custom_status_screen.h"
#include "hid_indicators.h"

#define LED_NLCK 0x01
#define LED_CLCK 0x02
#define LED_SLCK 0x04

struct hid_indicators_state {
    uint8_t indicators;
};

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

static void set_hid_indicators(struct zmk_widget_hid_indicators *widget,
                               struct hid_indicators_state state) {
    bool caps = (state.indicators & LED_CLCK) != 0;
    bool num = (state.indicators & LED_NLCK) != 0;
    bool scrl = (state.indicators & LED_SLCK) != 0;

    if (!caps && !num && !scrl) {
        lv_label_set_text(widget->label, "SYS:OK");
        lv_obj_set_style_bg_color(widget->obj, CYBER_BG(), 0);
        lv_obj_set_style_border_width(widget->obj, 0, 0);
        lv_obj_set_style_text_color(widget->label, CYBER_FG(), 0);
        return;
    }

    char text[8] = "";
    if (caps && !num && !scrl) {
        strncpy(text, "CAPS", sizeof(text) - 1);
    } else if (!caps && num && !scrl) {
        strncpy(text, "NUM", sizeof(text) - 1);
    } else if (!caps && !num && scrl) {
        strncpy(text, "SCRL", sizeof(text) - 1);
    } else {
        if (caps) {
            strncat(text, "C", sizeof(text) - strlen(text) - 1);
        }
        if (num) {
            strncat(text, "N", sizeof(text) - strlen(text) - 1);
        }
        if (scrl) {
            strncat(text, "S", sizeof(text) - strlen(text) - 1);
        }
        strncat(text, "LCK", sizeof(text) - strlen(text) - 1);
    }

    lv_label_set_text(widget->label, text);
    lv_obj_set_style_bg_color(widget->obj, CYBER_FG(), 0);
    lv_obj_set_style_border_width(widget->obj, 0, 0);
    lv_obj_set_style_text_color(widget->label, CYBER_BG(), 0);
}

static void hid_indicators_update_cb(struct hid_indicators_state state) {
    struct zmk_widget_hid_indicators *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        set_hid_indicators(widget, state);
    }
}

static struct hid_indicators_state hid_indicators_get_state(const zmk_event_t *eh) {
    const struct zmk_hid_indicators_changed *ev = as_zmk_hid_indicators_changed(eh);
    return (struct hid_indicators_state){
        .indicators = ev ? ev->indicators : 0,
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_hid_indicators, struct hid_indicators_state,
                            hid_indicators_update_cb, hid_indicators_get_state)
ZMK_SUBSCRIPTION(widget_hid_indicators, zmk_hid_indicators_changed);

int zmk_widget_hid_indicators_init(struct zmk_widget_hid_indicators *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(widget->obj, 55, 9);
    lv_obj_set_style_bg_color(widget->obj, CYBER_BG(), 0);
    lv_obj_set_style_bg_opa(widget->obj, LV_OPA_COVER, 0);

    widget->label = lv_label_create(widget->obj);
    lv_obj_set_style_text_color(widget->label, CYBER_FG(), 0);
    lv_obj_align(widget->label, LV_ALIGN_CENTER, 0, 0);

    sys_slist_append(&widgets, &widget->node);
    widget_hid_indicators_init();

    return 0;
}

lv_obj_t *zmk_widget_hid_indicators_obj(struct zmk_widget_hid_indicators *widget) {
    return widget->obj;
}

/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

#include "../custom_status_screen.h"
#include "layer_status.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct layer_status_state {
    uint8_t index;
    const char *label;
};

static void set_layer_symbol(struct zmk_widget_layer_status *widget,
                             struct layer_status_state state) {
    char text[34];

    if (state.label == NULL || state.label[0] == '\0') {
        snprintf(text, sizeof(text), ">L%u", state.index);
    } else {
        snprintf(text, sizeof(text), ">%s", state.label);
    }

    lv_label_set_text(widget->label, text);

    if (state.index > 0) {
        /* Active non-base layer: inverted solid glowing cyber banner */
        lv_obj_set_style_bg_color(widget->obj, CYBER_FG(), 0);
        lv_obj_set_style_text_color(widget->label, CYBER_BG(), 0);
    } else {
        /* Base layer: framed cyber header */
        lv_obj_set_style_bg_color(widget->obj, CYBER_BG(), 0);
        lv_obj_set_style_text_color(widget->label, CYBER_FG(), 0);
    }
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct zmk_widget_layer_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        set_layer_symbol(widget, state);
    }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    uint8_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index,
        .label = zmk_keymap_layer_name(index),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)
ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

int zmk_widget_layer_status_init(struct zmk_widget_layer_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(widget->obj, 76, 10);
    lv_obj_set_style_bg_color(widget->obj, CYBER_BG(), 0);
    lv_obj_set_style_bg_opa(widget->obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(widget->obj, 1, 0);
    lv_obj_set_style_border_color(widget->obj, CYBER_FG(), 0);

    widget->label = lv_label_create(widget->obj);
    lv_obj_set_width(widget->label, CONFIG_ZMK_CYBERCAT_LAYER_SCROLL_WIDTH);
    lv_label_set_long_mode(widget->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(widget->label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(widget->label, CYBER_FG(), 0);
    lv_obj_align(widget->label, LV_ALIGN_CENTER, 0, 0);

    sys_slist_append(&widgets, &widget->node);
    widget_layer_status_init();

    return 0;
}

lv_obj_t *zmk_widget_layer_status_obj(struct zmk_widget_layer_status *widget) {
    return widget->obj;
}

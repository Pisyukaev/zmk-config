/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <dt-bindings/zmk/modifiers.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>

#include "../custom_status_screen.h"
#include "modifiers.h"

struct modifiers_state {
    uint8_t modifiers;
};

struct mod_keycap {
    uint8_t mask;
    const char *text;
    lv_obj_t *box;
    lv_obj_t *label;
    bool active;
};

#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_MAC_MODIFIERS)
static struct mod_keycap keycaps[] = {
    {.mask = MOD_LCTL | MOD_RCTL, .text = "C"},
    {.mask = MOD_LALT | MOD_RALT, .text = "O"},
    {.mask = MOD_LGUI | MOD_RGUI, .text = "G"},
    {.mask = MOD_LSFT | MOD_RSFT, .text = "S"},
};
#else
static struct mod_keycap keycaps[] = {
    {.mask = MOD_LGUI | MOD_RGUI, .text = "W"},
    {.mask = MOD_LALT | MOD_RALT, .text = "A"},
    {.mask = MOD_LCTL | MOD_RCTL, .text = "C"},
    {.mask = MOD_LSFT | MOD_RSFT, .text = "S"},
};
#endif

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

static void apply_keycap_state(struct mod_keycap *cap, bool is_active) {
    if (is_active) {
        lv_obj_set_y(cap->box, 0);
        lv_obj_set_style_bg_color(cap->box, CYBER_FG(), 0);
        lv_obj_set_style_text_color(cap->label, CYBER_BG(), 0);
    } else {
        lv_obj_set_y(cap->box, 1);
        lv_obj_set_style_bg_color(cap->box, CYBER_BG(), 0);
        lv_obj_set_style_text_color(cap->label, CYBER_FG(), 0);
    }
    cap->active = is_active;
}

static void set_modifiers(struct modifiers_state state) {
    for (size_t i = 0; i < ARRAY_SIZE(keycaps); i++) {
        bool is_active = (state.modifiers & keycaps[i].mask) != 0;
        if (is_active != keycaps[i].active) {
            apply_keycap_state(&keycaps[i], is_active);
        }
    }
}

static void modifiers_update_cb(struct modifiers_state state) {
    struct zmk_widget_modifiers *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        ARG_UNUSED(widget);
        set_modifiers(state);
    }
}

static struct modifiers_state modifiers_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct modifiers_state){
        .modifiers = zmk_hid_get_explicit_mods(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_modifiers, struct modifiers_state, modifiers_update_cb,
                            modifiers_get_state)
ZMK_SUBSCRIPTION(widget_modifiers, zmk_keycode_state_changed);

int zmk_widget_modifiers_init(struct zmk_widget_modifiers *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(widget->obj, 55, 14);

    for (size_t i = 0; i < ARRAY_SIZE(keycaps); i++) {
        lv_obj_t *box = lv_obj_create(widget->obj);
        lv_obj_remove_style_all(box);
        lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(box, 13, 13);
        lv_obj_set_pos(box, (lv_coord_t)(i * 14), 1);
        lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(box, 1, 0);
        lv_obj_set_style_border_color(box, CYBER_FG(), 0);

        lv_obj_t *label = lv_label_create(box);
        lv_label_set_text(label, keycaps[i].text);
        lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

        keycaps[i].box = box;
        keycaps[i].label = label;
        apply_keycap_state(&keycaps[i], false);
    }

    sys_slist_append(&widgets, &widget->node);
    widget_modifiers_init();

    return 0;
}

lv_obj_t *zmk_widget_modifiers_obj(struct zmk_widget_modifiers *widget) {
    return widget->obj;
}

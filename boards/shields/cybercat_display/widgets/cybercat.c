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
#include <zmk/events/keycode_state_changed.h>

#include "../custom_status_screen.h"
#include "cybercat.h"

#define CYBERCAT_TYPING_HOLD_MS 400
#define CYBERCAT_TURBO_WINDOW_MS 1000
#define CYBERCAT_TURBO_KEYS 5
#define CYBERCAT_TIMER_PERIOD_MS 250

LV_IMG_DECLARE(cybercat_idle_0);
LV_IMG_DECLARE(cybercat_idle_1);
LV_IMG_DECLARE(cybercat_type_left);
LV_IMG_DECLARE(cybercat_type_right);
LV_IMG_DECLARE(cybercat_turbo_0);
LV_IMG_DECLARE(cybercat_turbo_1);
LV_IMG_DECLARE(cybercat_sleep_0);
LV_IMG_DECLARE(cybercat_sleep_1);

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct cybercat_state {
    bool pressed;
};

static void set_frame(struct zmk_widget_cybercat *widget, const lv_img_dsc_t *frame) {
    if (widget->current_frame != frame) {
        lv_img_set_src(widget->img, frame);
        widget->current_frame = frame;
    }
}

static void update_energy_bar(struct zmk_widget_cybercat *widget) {
    for (int i = 0; i < CYBERCAT_ENERGY_BARS; i++) {
        if (i < widget->energy_level) {
            lv_obj_clear_flag(widget->bar_segs[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(widget->bar_segs[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void cybercat_timer_cb(lv_timer_t *timer) {
    struct zmk_widget_cybercat *widget = (struct zmk_widget_cybercat *)lv_timer_get_user_data(timer);
    if (!widget) {
        return;
    }

    int64_t now = k_uptime_get();
    int64_t elapsed = now - widget->last_key_ms;

    if (elapsed < CYBERCAT_TYPING_HOLD_MS && widget->last_key_ms > 0) {
        return;
    }

    if (widget->energy_level > 0) {
        widget->energy_level--;
        update_energy_bar(widget);
    }

    widget->idle_ticks++;

    if (elapsed >= CONFIG_ZMK_CYBERCAT_SLEEP_TIMEOUT_MS) {
        /* Peaceful breathing sleep cycle (~1s per frame) */
        if (((widget->idle_ticks / 4) % 2) == 0) {
            set_frame(widget, &cybercat_sleep_0);
        } else {
            set_frame(widget, &cybercat_sleep_1);
        }
    } else {
        /* Idle: subtle blink & steam cycle */
        if ((widget->idle_ticks % 4) == 3) {
            set_frame(widget, &cybercat_idle_1);
        } else {
            set_frame(widget, &cybercat_idle_0);
        }
    }
}

static void handle_keypress(struct zmk_widget_cybercat *widget) {
    int64_t now = k_uptime_get();

    widget->key_times[widget->key_idx] = now;
    widget->key_idx = (widget->key_idx + 1) % ARRAY_SIZE(widget->key_times);
    widget->last_key_ms = now;
    widget->idle_ticks = 0;
    widget->paw_toggle = !widget->paw_toggle;

    uint8_t recent = 0;
    for (size_t i = 0; i < ARRAY_SIZE(widget->key_times); i++) {
        if (widget->key_times[i] > 0 && (now - widget->key_times[i]) <= CYBERCAT_TURBO_WINDOW_MS) {
            recent++;
        }
    }

    uint8_t boosted = MIN(CYBERCAT_ENERGY_BARS, widget->energy_level + 2);
    uint8_t target = MIN(CYBERCAT_ENERGY_BARS, MAX(boosted, recent + 2));
    if (target != widget->energy_level) {
        widget->energy_level = target;
        update_energy_bar(widget);
    }

    const lv_img_dsc_t *next_frame;
    if (recent >= CYBERCAT_TURBO_KEYS) {
        next_frame = widget->paw_toggle ? &cybercat_turbo_0 : &cybercat_turbo_1;
    } else {
        next_frame = widget->paw_toggle ? &cybercat_type_left : &cybercat_type_right;
    }

    set_frame(widget, next_frame);
}

static struct cybercat_state cybercat_get_state(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    return (struct cybercat_state){
        .pressed = (ev != NULL) ? ev->state : false,
    };
}

static void cybercat_update_cb(struct cybercat_state state) {
    if (!state.pressed) {
        return;
    }

    struct zmk_widget_cybercat *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        handle_keypress(widget);
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_cybercat, struct cybercat_state, cybercat_update_cb,
                            cybercat_get_state)
ZMK_SUBSCRIPTION(widget_cybercat, zmk_keycode_state_changed);

int zmk_widget_cybercat_init(struct zmk_widget_cybercat *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(widget->obj, 64, 50);

    widget->img = lv_img_create(widget->obj);
    lv_obj_set_pos(widget->img, 0, 0);
    widget->current_frame = NULL;
    set_frame(widget, &cybercat_idle_0);

    /* Segmented cyber energy / typing-activity bar (64x7) */
    lv_obj_t *bar_frame = lv_obj_create(widget->obj);
    lv_obj_remove_style_all(bar_frame);
    lv_obj_clear_flag(bar_frame, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar_frame, 64, 7);
    lv_obj_set_pos(bar_frame, 0, 43);
    lv_obj_set_style_bg_color(bar_frame, CYBER_BG(), 0);
    lv_obj_set_style_bg_opa(bar_frame, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar_frame, 1, 0);
    lv_obj_set_style_border_color(bar_frame, CYBER_FG(), 0);

    for (int i = 0; i < CYBERCAT_ENERGY_BARS; i++) {
        lv_obj_t *seg = lv_obj_create(bar_frame);
        lv_obj_remove_style_all(seg);
        lv_obj_clear_flag(seg, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(seg, 4, 3);
        lv_obj_set_pos(seg, 2 + i * 6, 2);
        lv_obj_set_style_bg_color(seg, CYBER_FG(), 0);
        lv_obj_set_style_bg_opa(seg, LV_OPA_COVER, 0);
        lv_obj_add_flag(seg, LV_OBJ_FLAG_HIDDEN);
        widget->bar_segs[i] = seg;
    }

    memset(widget->key_times, 0, sizeof(widget->key_times));
    widget->last_key_ms = 0;
    widget->idle_ticks = 0;
    widget->key_idx = 0;
    widget->energy_level = 0;
    widget->paw_toggle = false;

    sys_slist_append(&widgets, &widget->node);
    widget_cybercat_init();

    widget->timer = lv_timer_create(cybercat_timer_cb, CYBERCAT_TIMER_PERIOD_MS, widget);

    return 0;
}

lv_obj_t *zmk_widget_cybercat_obj(struct zmk_widget_cybercat *widget) {
    return widget->obj;
}

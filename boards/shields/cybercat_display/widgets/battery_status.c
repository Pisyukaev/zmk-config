/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#include "../custom_status_screen.h"
#include "battery_status.h"

#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
#define SOURCE_OFFSET 1
#define ROW_PITCH 9
#else
#define SOURCE_OFFSET 0
#define ROW_PITCH 11
#endif

#ifndef ZMK_SPLIT_BLE_PERIPHERAL_COUNT
#define ZMK_SPLIT_BLE_PERIPHERAL_COUNT 0
#endif

#define BATTERY_SLOTS (ZMK_SPLIT_BLE_PERIPHERAL_COUNT + SOURCE_OFFSET)
#define BATTERY_FILL_MAX_W 8

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct battery_state {
    uint8_t source;
    uint8_t level;
    bool usb_present;
};

struct battery_row {
    lv_obj_t *fill;
    lv_obj_t *label;
    bool is_dongle;
};

#if BATTERY_SLOTS > 0
static struct battery_row battery_rows[BATTERY_SLOTS];
#endif

static const char *slot_name(uint8_t slot) {
#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
    if (slot == 0) {
        return "D";
    }
    uint8_t p_idx = slot - 1;
#else
    uint8_t p_idx = slot;
#endif

#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_SWAP_PERIPHERALS)
    return (p_idx == 0) ? "R" : "L";
#else
    return (p_idx == 0) ? "L" : "R";
#endif
}

static void set_battery_row(struct battery_state state) {
#if BATTERY_SLOTS > 0
    if (state.source >= BATTERY_SLOTS) {
        return;
    }

    struct battery_row *row = &battery_rows[state.source];
    if (!row->fill || !row->label) {
        return;
    }

    uint8_t level = MIN(state.level, 100);

    if (level == 0 && !state.usb_present) {
        lv_obj_add_flag(row->fill, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(row->label, " --%");
        return;
    }

    uint8_t fill_w = (uint8_t)((level * BATTERY_FILL_MAX_W + 50) / 100);
    if (level > 0 && fill_w == 0) {
        fill_w = 1;
    }

    if (fill_w > 0) {
        lv_obj_set_size(row->fill, fill_w, 3);
        lv_obj_clear_flag(row->fill, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(row->fill, LV_OBJ_FLAG_HIDDEN);
    }

    if (state.usb_present && level == 0) {
        lv_label_set_text(row->label, " USB");
    } else {
        lv_label_set_text_fmt(row->label, "%3u%%", level);
    }
#else
    ARG_UNUSED(state);
#endif
}

static void battery_status_update_cb(struct battery_state state) {
    struct zmk_widget_dongle_battery_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        ARG_UNUSED(widget);
        set_battery_row(state);
    }
}

static struct battery_state peripheral_battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_peripheral_battery_state_changed *ev =
        as_zmk_peripheral_battery_state_changed(eh);
    return (struct battery_state){
        .source = ev ? (uint8_t)(ev->source + SOURCE_OFFSET) : 0,
        .level = ev ? ev->state_of_charge : 0,
        .usb_present = false,
    };
}

#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
static struct battery_state central_battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
    return (struct battery_state){
        .source = 0,
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#else
        .usb_present = false,
#endif
    };
}
#endif

static struct battery_state battery_status_get_state(const zmk_event_t *eh) {
    if (eh != NULL && as_zmk_peripheral_battery_state_changed(eh) != NULL) {
        return peripheral_battery_status_get_state(eh);
    }
#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
    return central_battery_status_get_state(eh);
#else
    return (struct battery_state){
        .source = 0xFF,
        .level = 0,
        .usb_present = false,
    };
#endif
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_dongle_battery_status, struct battery_state,
                            battery_status_update_cb, battery_status_get_state)

ZMK_SUBSCRIPTION(widget_dongle_battery_status, zmk_peripheral_battery_state_changed);

#if IS_ENABLED(CONFIG_ZMK_CYBERCAT_DONGLE_BATTERY)
#if !IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
ZMK_SUBSCRIPTION(widget_dongle_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_dongle_battery_status, zmk_usb_conn_state_changed);
#endif
#endif
#endif

int zmk_widget_dongle_battery_status_init(struct zmk_widget_dongle_battery_status *widget,
                                          lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
#if BATTERY_SLOTS > 0
    lv_obj_set_size(widget->obj, 56, BATTERY_SLOTS * ROW_PITCH);

    for (int i = 0; i < BATTERY_SLOTS; i++) {
        lv_coord_t ry = i * ROW_PITCH;

        lv_obj_t *id_label = lv_label_create(widget->obj);
        lv_label_set_text(id_label, slot_name((uint8_t)i));
        lv_obj_set_style_text_color(id_label, CYBER_FG(), 0);
        lv_obj_set_pos(id_label, 0, ry);

        /* Cyber battery shell (12x7) + terminal nub (1x3) */
        lv_obj_t *shell = lv_obj_create(widget->obj);
        lv_obj_remove_style_all(shell);
        lv_obj_clear_flag(shell, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(shell, 12, 7);
        lv_obj_set_pos(shell, 9, ry + 1);
        lv_obj_set_style_bg_color(shell, CYBER_BG(), 0);
        lv_obj_set_style_bg_opa(shell, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(shell, 1, 0);
        lv_obj_set_style_border_color(shell, CYBER_FG(), 0);

        lv_obj_t *nub = lv_obj_create(widget->obj);
        lv_obj_remove_style_all(nub);
        lv_obj_clear_flag(nub, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(nub, 1, 3);
        lv_obj_set_pos(nub, 21, ry + 3);
        lv_obj_set_style_bg_color(nub, CYBER_FG(), 0);
        lv_obj_set_style_bg_opa(nub, LV_OPA_COVER, 0);

        lv_obj_t *fill = lv_obj_create(shell);
        lv_obj_remove_style_all(fill);
        lv_obj_clear_flag(fill, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(fill, 0, 3);
        lv_obj_set_pos(fill, 2, 2);
        lv_obj_set_style_bg_color(fill, CYBER_FG(), 0);
        lv_obj_set_style_bg_opa(fill, LV_OPA_COVER, 0);
        lv_obj_add_flag(fill, LV_OBJ_FLAG_HIDDEN);

        lv_obj_t *pct_label = lv_label_create(widget->obj);
        lv_label_set_text(pct_label, " --%");
        lv_obj_set_style_text_color(pct_label, CYBER_FG(), 0);
        lv_obj_set_pos(pct_label, 24, ry);

        battery_rows[i] = (struct battery_row){
            .fill = fill,
            .label = pct_label,
            .is_dongle = (SOURCE_OFFSET == 1 && i == 0),
        };
    }
#else
    lv_obj_set_size(widget->obj, 56, 9);
#endif

    sys_slist_append(&widgets, &widget->node);
    widget_dongle_battery_status_init();

    return 0;
}

lv_obj_t *zmk_widget_dongle_battery_status_obj(struct zmk_widget_dongle_battery_status *widget) {
    return widget->obj;
}

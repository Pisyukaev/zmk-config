/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#endif

#include "../custom_status_screen.h"
#include "output_status.h"

LV_IMG_DECLARE(cyber_sym_usb);
LV_IMG_DECLARE(cyber_sym_bt);
LV_IMG_DECLARE(cyber_sym_ok);
LV_IMG_DECLARE(cyber_sym_nok);
LV_IMG_DECLARE(cyber_sym_open);

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct output_status_state {
    struct zmk_endpoint_instance selected_endpoint;
    enum zmk_transport preferred_transport;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
    bool usb_is_hid_ready;
};

static struct output_status_state get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    struct output_status_state st;

    st.selected_endpoint = zmk_endpoint_get_selected();
    st.preferred_transport = zmk_endpoint_get_preferred_transport();

#if IS_ENABLED(CONFIG_ZMK_BLE)
    st.active_profile_index = zmk_ble_active_profile_index();
    st.active_profile_connected = zmk_ble_active_profile_is_connected();
    st.active_profile_bonded = !zmk_ble_active_profile_is_open();
#else
    st.active_profile_index = 0;
    st.active_profile_connected = false;
    st.active_profile_bonded = false;
#endif

    st.usb_is_hid_ready = zmk_usb_is_hid_ready();
    return st;
}

static void set_status_symbol(struct zmk_widget_output_status *widget,
                              struct output_status_state state) {
    enum zmk_transport transport = state.selected_endpoint.transport;
    bool connected = (transport != ZMK_TRANSPORT_NONE);

    if (!connected) {
        transport = state.preferred_transport;
    }

    if (transport == ZMK_TRANSPORT_USB) {
        lv_obj_clear_flag(widget->usb_line, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(widget->bt_line, LV_OBJ_FLAG_HIDDEN);
    } else if (transport == ZMK_TRANSPORT_BLE) {
        lv_obj_add_flag(widget->usb_line, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(widget->bt_line, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(widget->usb_line, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(widget->bt_line, LV_OBJ_FLAG_HIDDEN);
    }

    if (state.usb_is_hid_ready && connected) {
        lv_img_set_src(widget->usb_status, &cyber_sym_ok);
    } else {
        lv_img_set_src(widget->usb_status, &cyber_sym_nok);
    }

    if (state.active_profile_index >= 0 && state.active_profile_index < 9) {
        lv_label_set_text_fmt(widget->bt_num, "%d", state.active_profile_index + 1);
    } else {
        lv_label_set_text(widget->bt_num, "?");
    }

    if (state.active_profile_bonded) {
        lv_img_set_src(widget->bt_status,
                       state.active_profile_connected ? &cyber_sym_ok : &cyber_sym_nok);
    } else {
        lv_img_set_src(widget->bt_status, &cyber_sym_open);
    }
}

static void output_status_update_cb(struct output_status_state state) {
    struct zmk_widget_output_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        set_status_symbol(widget, state);
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);

static lv_obj_t *create_underline(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w) {
    lv_obj_t *line = lv_obj_create(parent);
    lv_obj_remove_style_all(line);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(line, w, 1);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_style_bg_color(line, CYBER_FG(), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
    return line;
}

int zmk_widget_output_status_init(struct zmk_widget_output_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(widget->obj, 46, 10);

    widget->usb_icon = lv_img_create(widget->obj);
    lv_img_set_src(widget->usb_icon, &cyber_sym_usb);
    lv_obj_set_pos(widget->usb_icon, 0, 0);

    widget->usb_status = lv_img_create(widget->obj);
    lv_img_set_src(widget->usb_status, &cyber_sym_nok);
    lv_obj_set_pos(widget->usb_status, 11, 2);

    widget->usb_line = create_underline(widget->obj, 0, 9, 16);

    widget->bt_icon = lv_img_create(widget->obj);
    lv_img_set_src(widget->bt_icon, &cyber_sym_bt);
    lv_obj_set_pos(widget->bt_icon, 19, 0);

    widget->bt_num = lv_label_create(widget->obj);
    lv_label_set_text(widget->bt_num, "1");
    lv_obj_set_style_text_color(widget->bt_num, CYBER_FG(), 0);
    lv_obj_set_pos(widget->bt_num, 27, 0);

    widget->bt_status = lv_img_create(widget->obj);
    lv_img_set_src(widget->bt_status, &cyber_sym_open);
    lv_obj_set_pos(widget->bt_status, 36, 2);

    widget->bt_line = create_underline(widget->obj, 19, 9, 22);

    sys_slist_append(&widgets, &widget->node);
    widget_output_status_init();

    return 0;
}

lv_obj_t *zmk_widget_output_status_obj(struct zmk_widget_output_status *widget) {
    return widget->obj;
}

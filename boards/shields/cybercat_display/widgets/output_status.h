/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>

struct zmk_widget_output_status {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_obj_t *usb_icon;
    lv_obj_t *usb_status;
    lv_obj_t *usb_line;
    lv_obj_t *bt_icon;
    lv_obj_t *bt_num;
    lv_obj_t *bt_status;
    lv_obj_t *bt_line;
};

int zmk_widget_output_status_init(struct zmk_widget_output_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_output_status_obj(struct zmk_widget_output_status *widget);

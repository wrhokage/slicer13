#pragma once
#include "lvgl.h"

typedef enum {
    SERVICE_CAL_THICKNESS = 0,
    SERVICE_CAL_TOUCH,
    SERVICE_CAL_DEPOSIT,
    SERVICE_SHARPEN,
    SERVICE_CLEANING
} service_action_t;

typedef void (*service_back_cb_t)(void);
typedef void (*service_select_cb_t)(service_action_t action);

void screen_service_show(service_select_cb_t sel_cb, service_back_cb_t back_cb);

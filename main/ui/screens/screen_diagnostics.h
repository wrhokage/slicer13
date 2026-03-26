#pragma once
#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

typedef void (*diag_back_cb_t)(void);

void screen_diagnostics_show(diag_back_cb_t back_cb);

/* Call these from your real control layer later */
void diag_set_safety(bool estop_ok, bool guard_ok, bool home_ok);
void diag_set_knife(bool contactor_on);
void diag_set_motor(uint8_t id, uint16_t rpm_pct, uint8_t pwm_pct, bool tach_ok, bool thermal_ok);
void diag_set_status(const char *text);

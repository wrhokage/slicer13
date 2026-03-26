#ifndef SCREEN_OPERATE_H
#define SCREEN_OPERATE_H

#include "lvgl.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t thickness_tenths_mm;
    uint16_t conveyor_pct;
    uint16_t carriage_pct; 
    uint16_t chain_pct;    
    uint16_t feed_pct;     
    bool running;
} operate_state_t;

typedef void (*operate_back_cb_t)(void);

void screen_operate_show(operate_back_cb_t back_fn);
void operate_set_state(const operate_state_t *s);

#endif
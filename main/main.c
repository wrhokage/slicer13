/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_check.h"
#include "esp_memory_utils.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h" // For the Heartbeat Timer

#include "lvgl.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp_board_extra.h"

#include "ui/screens/screen_startup.h"
#include "ui/screens/screen_menu.h"
#include "ui/screens/screen_diagnostics.h"
#include "ui/screens/screen_operate.h"

/* --- RUMBA32 COMMS HEADERS --- */
#include "rumba_uart.h"
#include "rumba_comms.h"

static const char *TAG = "A400";

/* ======== HEARTBEAT TIMER CALLBACK ======== */
static void heartbeat_timer_cb(TimerHandle_t xTimer) {
    // Ping the RUMBA32 every 1 second so it knows the UI is still alive
rumba_comms_send_heartbeat();}


/* ======== UI FLOW CALLBACKS (DEFINE ONCE ONLY) ======== */
static void menu_cb(menu_action_t action);

static void show_menu_again(void)
{
    screen_menu_show(menu_cb);
}

static void menu_cb(menu_action_t action)
{
    switch(action) {
        case MENU_DIAGNOSTICS:
            screen_diagnostics_show(show_menu_again);
            break;
        case MENU_OPERATE:
            screen_operate_show(show_menu_again);
            break;
        case MENU_SERVICE:
        default:
            screen_menu_show(menu_cb);
            break;
    }
}

static void startup_done(void)
{
    screen_menu_show(menu_cb);
}

static void ui_show_boot_flow(void)
{
    screen_startup_show(startup_done);
}

/* ======== APP MAIN ======== */

void app_main(void)
{
    /* 1. Initialize NVS (Required by many ESP-IDF background processes) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* 2. Initialize the RUMBA32 UART Bridge */
    ESP_LOGI(TAG, "Initializing RUMBA32 UART Bridge...");
    rumba_uart_init(); // <-- FIXED: Correct initialization function
    
    /* 3. Start Safety Heartbeat Timer */
    TimerHandle_t heartbeat_timer = xTimerCreate(
        "HeartbeatTimer",           
        pdMS_TO_TICKS(1000),        // 1000ms period
        pdTRUE,                     // Auto-reload enabled
        (void *)0,                  
        heartbeat_timer_cb          
    );

    if (heartbeat_timer != NULL) {
        xTimerStart(heartbeat_timer, 0);
        ESP_LOGI(TAG, "Safety Heartbeat Timer Started (1000ms)");
    }

    /* 4. Start display + LVGL (Waveshare BSP) */
    bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
        .buffer_size = BSP_LCD_DRAW_BUFF_SIZE,
        .double_buffer = BSP_LCD_DRAW_BUFF_DOUBLE,
        .flags = {
            .buff_dma = true,
            .buff_spiram = true,
            .sw_rotate = true,
        }
    };

    lv_display_t *disp = bsp_display_start_with_config(&cfg);
    bsp_display_backlight_on();

    if (disp != NULL) {
        bsp_display_rotate(disp, LV_DISPLAY_ROTATION_180);
    }

    /* 5. Lock LVGL before creating UI objects */
    bsp_display_lock(0);

    /* Replace demo call with our boot flow */
    ui_show_boot_flow();

    bsp_display_unlock();

    ESP_LOGI(TAG, "UI started successfully");
}
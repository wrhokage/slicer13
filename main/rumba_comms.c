#include "rumba_comms.h"
#include "rumba_uart.h"
#include "cJSON.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string.h>

// UI headers and semaphores remain commented out to prevent linker errors
// #include "ui.h" 
// extern SemaphoreHandle_t xGuiSemaphore; 

static const char *TAG = "RUMBA_COMMS";

// ==============================================================================
// 1. INCOMING DATA PARSER (From RUMBA32 -> To Screen)
// ==============================================================================

void rumba_parse_incoming_json(const char* json_string) {
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        ESP_LOGE(TAG, "Failed to parse JSON: %s", json_string);
        return;
    }

    cJSON *type = cJSON_GetObjectItem(root, "type");
    
    // --- Check for Log Messages ("type":"log") ---
    if (type != NULL && cJSON_IsString(type) && strcmp(type->valuestring, "log") == 0) {
        cJSON *msg = cJSON_GetObjectItem(root, "msg");
        if (msg != NULL && cJSON_IsString(msg)) {
            ESP_LOGW("RUMBA_LOG", ">> %s", msg->valuestring);
        }
    }

    // --- Check for Events ("evt") ---
    cJSON *evt = cJSON_GetObjectItem(root, "evt");
    if (evt != NULL && cJSON_IsString(evt)) {
        if (strcmp(evt->valuestring, "BOOT") == 0) {
            ESP_LOGI(TAG, "RUMBA32 System Booted and Ready.");
        }
        else if (strcmp(evt->valuestring, "SLICE_DONE") == 0) {
            ESP_LOGI(TAG, "Slicing Cycle Complete!");
        }
    }

    // --- Check for Status Updates ("type":"status") ---
    if (type != NULL && cJSON_IsString(type) && strcmp(type->valuestring, "status") == 0) {
        cJSON *cutting = cJSON_GetObjectItem(root, "cutting");
        if (cutting != NULL) {
            // Logic for updating "Running" icons could go here
        }
    }

    cJSON_Delete(root); 
}

// ==============================================================================
// 2. OUTGOING COMMAND BUILDERS (From Screen -> To RUMBA32)
// ==============================================================================

void rumba_comms_send_heartbeat(void) {
    rumba_uart_send_string("{\"cmd\":\"HEARTBEAT\"}\n");
}

/**
 * UPDATED: Sends all 5 parameters from the Operate Screen
 * thickness: tenths of mm (15 = 1.5mm)
 * conv/car/chain/feed: 0.0 to 1.0 float values
 */
void rumba_comms_send_start_recipe(uint16_t thickness, float conv, float carriage, float chain, float feed) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "cmd", "RUN_RECIPE");
    cJSON_AddNumberToObject(root, "thickness", thickness);
    
    // Rounding to 2 decimal places to keep the JSON string clean and readable
    cJSON_AddNumberToObject(root, "conv_speed", (float)((int)(conv * 100 + 0.5f)) / 100.0f);
    cJSON_AddNumberToObject(root, "car_speed",  (float)((int)(carriage * 100 + 0.5f)) / 100.0f);
    cJSON_AddNumberToObject(root, "chain_speed", (float)((int)(chain * 100 + 0.5f)) / 100.0f);
    cJSON_AddNumberToObject(root, "feed_speed",  (float)((int)(feed * 100 + 0.5f)) / 100.0f);
    
    char *json_string = cJSON_PrintUnformatted(root);
    
    char final_buffer[256]; 
    snprintf(final_buffer, sizeof(final_buffer), "%s\n", json_string);
    
    ESP_LOGI(TAG, "Sending Recipe: %s", final_buffer);
    rumba_uart_send_string(final_buffer);
    
    free(json_string);
    cJSON_Delete(root);
}

void rumba_comms_send_stop(void) {
    ESP_LOGW(TAG, "EMERGENCY STOP TRIGGERED!");
    rumba_uart_send_string("{\"cmd\":\"EMERGENCY_STOP\"}\n");
}

void rumba_comms_send_jog_motor(const char* motor, const char* dir, float speed) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "cmd", "SET_MOTOR");
    cJSON_AddStringToObject(root, "motor", motor);
    cJSON_AddStringToObject(root, "dir", dir);
    cJSON_AddNumberToObject(root, "speed", (float)((int)(speed * 100 + 0.5f)) / 100.0f);
    
    char *json_string = cJSON_PrintUnformatted(root);
    char final_buffer[128];
    snprintf(final_buffer, sizeof(final_buffer), "%s\n", json_string);
    
    rumba_uart_send_string(final_buffer);
    
    free(json_string);
    cJSON_Delete(root);
}
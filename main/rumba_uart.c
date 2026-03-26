#include "rumba_uart.h"
#include "rumba_comms.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "RUMBA_UART";

// --- UART Hardware Configuration ---
// Moved to the green expansion header to avoid USB serial conflicts!
// ESP32 IO2 (TX) ---> RUMBA32 PA10 (RX)
// ESP32 IO3 (RX) ---> RUMBA32 PA9 (TX)
// ESP32 GND      ---> RUMBA32 GND
#define TXD_PIN         (GPIO_NUM_2) 
#define RXD_PIN         (GPIO_NUM_3)

#define RUMBA_UART_PORT UART_NUM_1
#define UART_BAUD_RATE  115200
#define RX_BUF_SIZE     1024

// --- Background Task: Listen for Incoming Data ---
static void rumba_uart_rx_task(void *arg) {
    uint8_t* data = (uint8_t*) malloc(RX_BUF_SIZE);
    char line_buffer[512];
    int line_pos = 0;

    ESP_LOGI(TAG, "UART RX Task Started on RX Pin %d...", RXD_PIN);

    while (1) {
        // Read data from the UART buffer
        int rxBytes = uart_read_bytes(RUMBA_UART_PORT, data, RX_BUF_SIZE, 100 / portTICK_PERIOD_MS);
        
        if (rxBytes > 0) {
            // Tell us the moment physical bytes arrive, even if they aren't formatted correctly!
            ESP_LOGI(TAG, "Hardware triggered! Received %d raw bytes.", rxBytes);
            
            // Process incoming bytes one by one to find the newline '\n'
            for (int i = 0; i < rxBytes; i++) {
                char c = (char)data[i];
                
                if (c == '\n' || c == '\r') {
                    if (line_pos > 0) {
                        // We found a complete line! Null-terminate it.
                        line_buffer[line_pos] = '\0';
                        
                        ESP_LOGI(TAG, "Full Line Assembled: %s", line_buffer);
                        
                        // Hand it over to cJSON to parse
                        rumba_parse_incoming_json(line_buffer);
                        
                        // Reset line buffer for the next message
                        line_pos = 0; 
                    }
                } else {
                    // Prevent buffer overflow if a line is weirdly long
                    if (line_pos < sizeof(line_buffer) - 1) {
                        line_buffer[line_pos++] = c;
                    }
                }
            }
        }
    }
    free(data);
    vTaskDelete(NULL);
}

// --- Public Functions ---

void rumba_uart_init(void) {
    const uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // 1. Configure UART parameters
    uart_param_config(RUMBA_UART_PORT, &uart_config);

    // 2. Set UART pins
    uart_set_pin(RUMBA_UART_PORT, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // 3. Install UART driver
    uart_driver_install(RUMBA_UART_PORT, RX_BUF_SIZE * 2, 0, 0, NULL, 0);

    // 4. Start the background listening task
    // Using a relatively high priority to ensure we don't miss safety heartbeats
    xTaskCreate(rumba_uart_rx_task, "rumba_uart_rx_task", 4096, NULL, configMAX_PRIORITIES - 1, NULL);
    
    ESP_LOGI(TAG, "UART Initialized on TX:%d RX:%d at %d baud", TXD_PIN, RXD_PIN, UART_BAUD_RATE);
}

void rumba_uart_send_string(const char* str) {
    if (str != NULL) {
        uart_write_bytes(RUMBA_UART_PORT, str, strlen(str));
    }
}
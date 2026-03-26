#ifndef RUMBA_UART_H
#define RUMBA_UART_H

#ifdef __cplusplus
extern "C" {
#endif

// Initialize the UART hardware and start the background listening task
void rumba_uart_init(void);

// Send a raw string out over the TX pin
void rumba_uart_send_string(const char* str);

#ifdef __cplusplus
}
#endif

#endif // RUMBA_UART_H
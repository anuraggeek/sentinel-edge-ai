/* Src/drivers/link_uart.h - USART6 (PA11 TX, PA12 RX) link to the ESP32 hub, 115200 8N1 */
#ifndef LINK_UART_H
#define LINK_UART_H

#include <stdbool.h>

void link_uart_init(void);
void link_uart_puts(const char *s);
/* Returns true and the next received byte, if any (non-blocking). */
bool link_uart_getc(char *c);

#endif

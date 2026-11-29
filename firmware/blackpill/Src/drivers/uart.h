/* src/drivers/uart.h */
#ifndef UART_H
#define UART_H

void uart_init(void);
void uart_putchar(char c);
void uart_puts(const char *s);
void uart_print_int(int val);
void uart_trace_assert(const char *file, int line);

#endif

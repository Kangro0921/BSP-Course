/* =====================================================================
 * uart.h — USART1 串口驱动接口（第 4 课）
 *
 * 72MHz APB2 时钟，PA9=TX / PA10=RX，115200-8-N-1。
 * uart_printf 是自己实现的迷你版（不依赖任何 C 库）。
 * ===================================================================== */
#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart1_init(uint32_t baud);        /* 时钟+引脚+波特率+使能 */
void uart_putc(char c);                /* 发送一个字符（\n 自动补 \r）*/
char uart_getc(void);                  /* 阻塞接收一个字符 */
void uart_puts(const char *s);         /* 发送字符串 */
void uart_printf(const char *fmt, ...);/* 迷你 printf：%d %u %x %c %s %% */

#endif /* UART_H */

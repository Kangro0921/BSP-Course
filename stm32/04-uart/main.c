/* =====================================================================
 * main.c — 第 4 课：串口 + 自己实现的 printf
 *
 * 硬件连接：板载 CH340 USB 转串口（USB_232 口），
 *           jumper 帽把 PA9/PA10 接到 CH340，插 USB 线即得虚拟 COM 口。
 *           电脑端用任意串口终端（MobaXterm/PuTTY/SSCOM）开 115200-8-N-1。
 *
 * 演示：开机横幅 + 每秒心跳计数（用第 3 课的 72MHz 时钟）。
 * ===================================================================== */
#include "led.h"
#include "rcc.h"
#include "uart.h"

static void busy_delay(volatile uint32_t count)
{
    while (count--) {
        __asm__ volatile ("nop");
    }
}

int main(void)
{
    rcc_sysclk_72mhz_init();    /* 72MHz：波特率的时钟基础 */
    led_init();
    uart1_init(115200);

    uart_printf("\n==============================\n");
    uart_printf(" BSP Course - Lesson 4 UART \n");
    uart_printf(" SYSCLK = 72MHz, %d-8-N-1\n", 115200);
    uart_printf(" hex=%x dec=%d neg=%d str=%s\n", 0xBEEF, 42, -7, "hello");
    uart_printf("==============================\n");

    uint32_t uptime = 0;
    for (;;) {
        uart_printf("uptime = %d s\n", uptime++);
        led0_toggle();
        led1_toggle();
        busy_delay(4500000);    /* 72MHz 下约 0.3 秒（=8MHz 时代的 4.5M 拍）*/
    }
}

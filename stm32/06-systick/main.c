/* =====================================================================
 * main.c — 第 6 课：SysTick 全局节拍
 *
 * 对比第 1~5 课：再没有 busy_delay！
 *   - LED 心跳：非阻塞（主循环查表决定闪不闪，不"睡"）
 *   - 串口输出：每整秒打印一次开机时长
 *   - 按键（沿用第 5 课）：WK_UP 按下翻转绿灯，计数打印
 * 这种"主循环查时间"的写法 = RTOS 时间片的雏形（第 7 课展开）。
 * ===================================================================== */
#include "led.h"
#include "rcc.h"
#include "uart.h"
#include "systick.h"
#include "exti.h"
#include "gpio.h"
#include "board.h"
#include "stm32f103.h"

static volatile uint32_t key_count = 0;

void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & (1UL << 0)) {
        EXTI->PR = (1UL << 0);
        key_count++;
        led1_toggle();
    }
}

int main(void)
{
    rcc_sysclk_72mhz_init();
    led_init();
    uart1_init(115200);
    systick_init();                     /* 从此系统有了"时间" */

    gpio_init(KEY_WKUP_PORT, KEY_WKUP_PIN, GPIO_MODE_INPUT_PD);
    exti_init(KEY_WKUP_PORT, KEY_WKUP_PIN, EXTI_TRIGGER_RISING);

    uart_printf("\n=== Lesson 6: SysTick ===\n");

    uint32_t last_sec = 0;              /* 上次打印时的秒数 */
    uint32_t last_key = 0;
    uint32_t last_blink = 0;            /* 上次心跳的毫秒数 */

    for (;;) {
        uint32_t now = systick_ms();

        /* 心跳灯：每 500ms 翻一次，纯查表，不阻塞 */
        if (now - last_blink >= 500) {
            last_blink = now;
            led0_toggle();
        }

        /* 每整秒打印 uptime */
        if (now - last_sec >= 1000) {
            last_sec = now;
            uart_printf("uptime = %d.%03d s\n", now / 1000, now % 1000);
        }

        /* 按键事件（沿用第 5 课的标志模式）*/
        if (key_count != last_key) {
            last_key = key_count;
            uart_printf("key_count = %d\n", key_count);
        }
    }
}

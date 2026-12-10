/* =====================================================================
 * main.c — 第 7 课：BSP 架构整合演示（阶段一收官）
 *
 * 应用层的"终极形态"：除了业务流程，没有任何硬件细节。
 * 全部能力来自 BSP：时钟 / LED / 串口 / 中断 / 时间。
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
    }
}

int main(void)
{
    /* 开机四部曲：时钟 → BSP 模块 → 横幅 → 主循环 */
    rcc_sysclk_72mhz_init();
    led_init();
    uart1_init(115200);
    systick_init();

    gpio_init(KEY_WKUP_PORT, KEY_WKUP_PIN, GPIO_MODE_INPUT_PD);
    exti_init(KEY_WKUP_PORT, KEY_WKUP_PIN, EXTI_TRIGGER_RISING);

    uart_printf("\n====================================\n");
    uart_printf("  BSP Course Phase 1 - FINAL DEMO\n");
    uart_printf("  %s @ %dMHz, %d bps\n", "STM32F103ZET6", 72, 115200);
    uart_printf("  modules: rcc/gpio/led/uart/exti/systick\n");
    uart_printf("====================================\n");

    uint32_t last_sec = 0, last_key = 0, last_blink = 0;

    for (;;) {
        uint32_t now = systick_ms();

        /* 500ms 心跳（非阻塞查表）*/
        if (now - last_blink >= 500) {
            last_blink = now;
            led0_toggle();
        }

        /* 每秒状态报告 */
        if (now - last_sec >= 1000) {
            last_sec = now;
            uart_printf("uptime=%d.%03ds keys=%d\n",
                        now / 1000, now % 1000, key_count);
        }

        /* 按键事件 */
        if (key_count != last_key) {
            last_key = key_count;
            uart_printf("WK_UP pressed!\n");
        }
    }
}

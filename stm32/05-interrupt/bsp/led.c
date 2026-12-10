/* =====================================================================
 * led.c — 板级 LED 驱动实现（第 2 课）
 *
 * 极性适配：board.h 里 LED0_ACTIVE_LOW=1 表示低电平点亮。
 * led.c 把"亮/灭"翻译成引脚的"低/高"——上层永远只说亮灭，
 * 不关心电路怎么接的。换一块高电平点亮的板子，只改 board.h。 */
#include "led.h"
#include "gpio.h"
#include "board.h"

static void led0_raw(uint8_t level)     /* level = 引脚最终电平 */
{
#if LED0_ACTIVE_LOW
    gpio_write(LED0_PORT, LED0_PIN, !level);
#else
    gpio_write(LED0_PORT, LED0_PIN, level);
#endif
}

static void led1_raw(uint8_t level)
{
#if LED1_ACTIVE_LOW
    gpio_write(LED1_PORT, LED1_PIN, !level);
#else
    gpio_write(LED1_PORT, LED1_PIN, level);
#endif
}

void led_init(void)
{
    gpio_clock_enable(LED0_PORT);
    gpio_clock_enable(LED1_PORT);
    gpio_init(LED0_PORT, LED0_PIN, GPIO_MODE_OUTPUT_PP_2M);
    gpio_init(LED1_PORT, LED1_PIN, GPIO_MODE_OUTPUT_PP_2M);
    led0_raw(0);    /* 默认全灭 */
    led1_raw(0);
}

void led0_set(uint8_t on)  { led0_raw(on);  }
void led1_set(uint8_t on)  { led1_raw(on);  }

void led0_toggle(void)     { gpio_toggle(LED0_PORT, LED0_PIN); }
void led1_toggle(void)     { gpio_toggle(LED1_PORT, LED1_PIN); }

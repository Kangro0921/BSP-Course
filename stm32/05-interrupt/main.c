/* =====================================================================
 * main.c — 第 5 课：外部中断（WK_UP 按键 → EXTI0 → 翻转绿灯）
 *
 * 硬件：WK_UP 按键接 PA0，按下 = 高电平（板载下拉），
 *       上升沿触发 EXTI0 → 中断服务函数 EXTI0_IRQHandler。
 *
 * 三个核心知识点都在注释里：
 *   1. 弱符号覆盖：EXTI0_IRQHandler 名字一字不差 → 覆盖 startup 默认值
 *   2. ISR 三原则：短、清挂起标志、共享变量用 volatile
 *   3. 主循环 + 中断的分工：ISR 里只记事件，业务逻辑放主循环
 * ===================================================================== */
#include "led.h"
#include "rcc.h"
#include "uart.h"
#include "exti.h"
#include "gpio.h"
#include "board.h"
#include "stm32f103.h"

/* volatile 必须！这个变量被 ISR 写、主循环读——
 * 没有 volatile 的话主循环可能读到优化进寄存器的旧值 */
static volatile uint32_t key_count = 0;

/* ---- 中断服务函数：名字一字不差，链接器用它覆盖弱定义 ----
 * ISR 三原则：
 *   ① 短！只做必须立刻做的事，重活留给主循环
 *   ② 清挂起标志（EXTI->PR 写 1 清除），不清会立刻再次进中断 = 风暴
 *   ③ 与主循环共享的变量加 volatile */
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & (1UL << 0)) {
        EXTI->PR = (1UL << 0);      /* 写 1 清除挂起（不是写 0！）*/
        key_count++;
        led1_toggle();              /* 按一下，绿灯翻转一次 */
    }
}

int main(void)
{
    rcc_sysclk_72mhz_init();
    led_init();
    uart1_init(115200);

    /* 按键引脚：下拉输入（未按时被拉到低，按下变高 = 上升沿）*/
    gpio_init(KEY_WKUP_PORT, KEY_WKUP_PIN, GPIO_MODE_INPUT_PD);

    /* 路由到 EXTI0 线，上升沿触发，使能 NVIC */
    exti_init(KEY_WKUP_PORT, KEY_WKUP_PIN, EXTI_TRIGGER_RISING);

    uart_printf("\n=== Lesson 5: EXTI demo ===\n");
    uart_printf("Press WK_UP key, green LED toggles\n");

    uint32_t last_seen = 0;
    for (;;) {
        /* 主循环只"看"事件（count 变了才打印），重活都在这做 */
        if (key_count != last_seen) {
            uart_printf("key pressed, count = %d\n", key_count);
            last_seen = key_count;
        }
        led0_toggle();              /* 心跳：证明主循环没被按键卡住 */
        for (volatile uint32_t i = 0; i < 4500000; i++) { }
    }
}

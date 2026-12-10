/* =====================================================================
 * systick.c — 系统滴答定时器实现（第 6 课）
 *
 * SysTick 是 Cortex-M 内核自带的 24 位倒计时器：
 *
 *   LOAD ──▶ VAL 从 LOAD 数到 0 ──▶ 归零瞬间置 COUNTFLAG/进中断 ──▶ 重装 LOAD
 *
 * 配置成 1ms 一跳：72MHz 主频下每 72000 个周期一次中断。
 * 和 busy_delay 的本质区别：计数发生在"后台"（硬件），
 * CPU 的 delay 只是"看表等时间"，主循环随时能干别的。
 * ===================================================================== */
#include "systick.h"
#include "stm32f103.h"

static volatile uint32_t s_ticks = 0;   /* 全局毫秒计数（ISR 写，随处读）*/

/* ---- 中断服务函数：名字一字不差，覆盖 startup 弱定义 ----
 * 49 天溢出坑的解法在 delay_ms 里（无符号减法天然抗回绕） */
void SysTick_Handler(void)
{
    s_ticks++;                          /* 一行即可，ISR 要短 */
}

void systick_init(void)
{
    /* 72MHz / 1000 = 72000 周期 = 1ms，重装值 = 周期数 - 1 */
    SYSTICK->LOAD = (72000000UL / 1000UL) - 1;
    SYSTICK->VAL  = 0;                  /* 写任意值即清零计数器 */
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE  /* 时钟 = HCLK(72MHz)，不 8 分频 */
                  | SYSTICK_CTRL_TICKINT    /* 归零触发中断          */
                  | SYSTICK_CTRL_ENABLE;    /* 启动！                */
}

uint32_t systick_ms(void)
{
    return s_ticks;
}

/* ---- 基于节拍的延时（非忙等死循环的升级版）----
 * 写法细节：用 无符号减法 比较，s_ticks 回绕（49 天溢出）时
 * 依然正确 —— 这是嵌入式时间管理的标准惯用法，面试必考。
 * 注意它仍是"忙等"，只是等的是全局时钟；真正非阻塞的用法
 * 是"时间片检查"（见 main.c 的 heartbeat），RTOS 的前身。 */
void delay_ms(uint32_t ms)
{
    uint32_t start = s_ticks;
    while ((s_ticks - start) < ms) {
        /* 等节拍累积 */
    }
}

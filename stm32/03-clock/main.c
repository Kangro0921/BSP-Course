/* =====================================================================
 * main.c — 第 3 课：时钟超频对照实验
 *
 * 肉眼可见的证明：同样的延时数字，72MHz 下比 8MHz 快 9 倍。
 *
 *   阶段 1：HSI 8MHz，慢速交替闪 3 轮（约 0.3 秒一拍）
 *   阶段 2：切换 HSE×9 → 72MHz
 *   阶段 3：同样的延时数字再闪 3 轮 → 快 9 倍！
 *   阶段 4：延时数字 ×9 补偿，恢复正常观感节奏，无限循环
 * ===================================================================== */
#include "led.h"
#include "rcc.h"

static void busy_delay(volatile uint32_t count)
{
    while (count--) {
        __asm__ volatile ("nop");
    }
}

/* 交替闪一拍（红亮绿灭 → 红灭绿亮）*/
static void blink_once(uint32_t half_period)
{
    led0_set(1);
    led1_set(0);
    busy_delay(half_period);
    led0_set(0);
    led1_set(1);
    busy_delay(half_period);
}

int main(void)
{
    led_init();

    /* ---- 阶段 1：默认 HSI 8MHz，慢速闪 3 轮 ---- */
    for (uint32_t i = 0; i < 3; i++) {
        blink_once(500000);
    }

    /* ---- 阶段 2：超频！HSE 8MHz × 9 = 72MHz ---- */
    rcc_sysclk_72mhz_init();

    /* ---- 阶段 3：同样的延时数字 → 眨眼间 3 轮（快 9 倍）---- */
    for (uint32_t i = 0; i < 3; i++) {
        blink_once(500000);
    }

    /* ---- 阶段 4：延时 ×9 补偿，恢复舒适观感节奏，无限循环 ---- */
    for (;;) {
        blink_once(4500000);
    }
}

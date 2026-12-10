/* =====================================================================
 * rcc.c — 时钟树驱动实现（第 3 课）
 *
 * 时钟树全景（RM0008 第 6 章）：
 *
 *   HSE 8MHz 晶振 ──┐
 *                   ├─▶ PLL ×9 ──▶ SYSCLK 72MHz ──┬─ AHB /1 ──▶ 72MHz（CPU/SRAM/DMA）
 *   HSI 8MHz RC  ───┘                             ├─ APB2 /1 ──▶ 72MHz（GPIO/USART1/ADC）
 *                                                 └─ APB1 /2 ──▶ 36MHz（USART2-5/TIM2-7）
 *
 * 为什么 APB1 必须 /2？硬件上限 36MHz，超了不保证工作。
 * 为什么先配 FLASH 等待周期？CPU 72MHz 后取指令比 flash 读出快，
 * 不插等待周期就从 flash 取指 = 取到"半截指令" = 立即跑飞。
 * ===================================================================== */
#include "rcc.h"
#include "stm32f103.h"

void rcc_sysclk_72mhz_init(void)
{
    /* ---- 1. FLASH 等待周期 = 2 + 开预取缓冲 ----
     * 必须在"超频之前"做：切换瞬间 CPU 立刻按新频率取指，
     * 等待周期晚一拍都不行。72MHz 区间对应 WS=2（手册表格）。 */
    FLASH->ACR = FLASH_ACR_LATENCY_2 | FLASH_ACR_PRFTBE;

    /* ---- 2. 打开外部晶振 HSE，死等它稳定 ----
     * 晶振起振需要时间（微秒级），HSERDY 置位才算数。
     * 真实产品里这里要加超时保护，超时则退回 HSI——教学版从简。 */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY)) {
        /* 自旋等待 */
    }

    /* ---- 3. 配置分频与 PLL 倍频（此时 PLL 还没开，随便改）----
     *   AHB  /1、APB2 /1、APB1 /2
     *   PLL 输入选 HSE，倍频 ×9：8MHz × 9 = 72MHz */
    RCC->CFGR = RCC_CFGR_HPRE_DIV1
              | RCC_CFGR_PPRE2_DIV1
              | RCC_CFGR_PPRE1_DIV2
              | RCC_CFGR_PLLSRC_HSE
              | RCC_CFGR_PLLMULL9;

    /* ---- 4. 开 PLL，死等锁定 ----
     * PLLRDY = 倍频后的 72MHz 已经稳定输出 */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) {
        /* 自旋等待 */
    }

    /* ---- 5. 把 SYSCLK 切到 PLL —— 历史性的一刻 ----
     * 切换是连续的：硬件先切时钟源，SWS 状态位翻转表示完成。
     * 从这行指令的下一条开始，CPU 就跑在 72MHz 上了。 */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
        /* 自旋等待切换完成 */
    }

    /* 至此：SYSCLK = 72MHz。同样一个 busy_delay(500000)，
     * 现在只耗费切换前的 1/9 时间 —— 见 main.c 的对照实验 */
}

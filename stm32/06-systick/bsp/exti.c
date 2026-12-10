/* =====================================================================
 * exti.c — 外部中断驱动实现（第 5 课）
 *
 * 信号路径全景（按键 → 中断服务函数）：
 *
 *   按键引脚 ──▶ AFIO->EXTICR 路由表 ──▶ EXTI 线 ──▶ 边沿检测 ──┐
 *   (GPIO 输入)     (PA=0..PE=4 选一路)      (EXTI0~15)   RTSR/FTSR │
 *                                                                  ▼
 *                                              EXTI->PR 挂起标志 ──▶ NVIC ──▶ ISR
 *                                              (写 1 清除)      (ISER 使能)
 *
 * F1 特色：EXTI 的端口路由在 AFIO 里（F4 之后叫 SYSCFG），
 * 所以 AFIO 的时钟也必须开，否则路由表写不进去。
 * ===================================================================== */
#include "exti.h"
#include "gpio.h"
#include "stm32f103.h"

/* 端口号：EXTICR 里 PA=0、PB=1、PC=2、PD=3、PE=4 */
static uint32_t port_index(GPIO_TypeDef *port)
{
    if      (port == GPIOA) return 0;
    else if (port == GPIOB) return 1;
    else if (port == GPIOC) return 2;
    else if (port == GPIOD) return 3;
    else if (port == GPIOE) return 4;
    return 0;
}

void exti_init(GPIO_TypeDef *port, uint8_t pin, exti_trigger_t trig)
{
    /* 1. 开时钟：引脚所在端口 + AFIO（路由表的载体）*/
    gpio_clock_enable(port);
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

    /* 2. 把该引脚所在的端口写进路由表。
     *    EXTICR[0]管线0~3、EXTICR[1]管线4~7……每 4 位一路由 */
    AFIO->EXTICR[pin / 4] |= port_index(port) << ((uint32_t)(pin % 4) * 4);

    /* 3. 解屏蔽 + 选择触发边沿 */
    EXTI->IMR |= (1UL << pin);                  /* 1 = 允许产生中断 */
    if (trig == EXTI_TRIGGER_RISING || trig == EXTI_TRIGGER_BOTH) {
        EXTI->RTSR |= (1UL << pin);             /* 上升沿 */
    }
    if (trig == EXTI_TRIGGER_FALLING || trig == EXTI_TRIGGER_BOTH) {
        EXTI->FTSR |= (1UL << pin);             /* 下降沿 */
    }

    /* 4. 使能 NVIC 中断（ISER 写 1 使能；IRQ 号 = 向量表位置）
     *    pin 0~4 各有独立 IRQ（6~10）；5~9 共用 23；10~15 共用 40 */
    uint32_t irq;
    if      (pin <= 4)  irq = IRQ_EXTI0 + pin;
    else if (pin <= 9)  irq = 23;
    else                irq = 40;
    NVIC->ISER[irq / 32] = 1UL << (irq % 32);

    /* 至此：引脚电平跳变 → 硬件自动进 ISR（vector 表对应入口）*/
}

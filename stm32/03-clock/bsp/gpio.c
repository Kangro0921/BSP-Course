/* =====================================================================
 * gpio.c — GPIO 芯片级驱动实现（第 2 课）
 * ===================================================================== */
#include "gpio.h"

/* ---- 时钟使能：查表把端口指针翻译成 APB2ENR 的位 ----
 * 这是"时钟门控"：STM32 默认关掉所有外设时钟省电，
 * 用任何外设前必须先开时钟，否则写寄存器没有任何效果。 */
void gpio_clock_enable(GPIO_TypeDef *port)
{
    uint32_t bit = 0;
    if      (port == GPIOA) bit = RCC_APB2ENR_IOPAEN;
    else if (port == GPIOB) bit = RCC_APB2ENR_IOPBEN;
    else if (port == GPIOC) bit = RCC_APB2ENR_IOPCEN;
    else if (port == GPIOD) bit = RCC_APB2ENR_IOPDEN;
    else if (port == GPIOE) bit = RCC_APB2ENR_IOPEEN;
    RCC->APB2ENR |= bit;
}

/* ---- 模式配置 ----
 * CRL 管引脚 0~7，CRH 管引脚 8~15，每引脚占 4 位：
 *   [3:2]=CNF  [1:0]=MODE
 * 套路依然是第 1 课的"先清后写"：
 *   &= ~(0xF << shift)  清出空地
 *   |=  (mode << shift) 写入新值 */
void gpio_init(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode)
{
    volatile uint32_t *cr = (pin < 8) ? &port->CRL : &port->CRH;
    uint32_t shift = (uint32_t)(pin % 8) * 4;

    *cr &= ~(0xFUL << shift);
    *cr |=  ((uint32_t)mode << shift);

    /* 上拉输入：手册要求 ODR 对应位写 1 才是上拉（写 0 是下拉）*/
    if (mode == GPIO_MODE_INPUT_PU) {
        port->ODR |= (1UL << pin);
    }
}

/* ---- 原子写：BSRR 低 16 位写 1 置位，高 16 位写 1 复位 ----
 * 为什么不用 ODR = value？
 *   ODR 是 32 位一起写——想改一个引脚就得先读出 ODR、改一位、写回。
 *   读-改-写期间若发生中断、且中断里也动这个端口，就会互相踩踏。
 *   BSRR 一次写只影响目标位，天然安全。 */
void gpio_write(GPIO_TypeDef *port, uint8_t pin, uint8_t value)
{
    if (value) {
        port->BSRR = (1UL << pin);            /* 置位 */
    } else {
        port->BSRR = (1UL << (16 + pin));     /* 复位 */
    }
}

/* ---- 读：IDR 的对应位即引脚当前电平 ---- */
uint8_t gpio_read(GPIO_TypeDef *port, uint8_t pin)
{
    return (uint8_t)((port->IDR >> pin) & 1UL);
}

/* ---- 翻转：读 ODR → 异或 → 写回 ----
 * 这三步不是原子的！如果中断在"读"和"写"之间也翻转了同一引脚，
 * 中断的那次翻转会被主循环的写回覆盖掉（丢失一次动作）。
 * 正确做法：临界区里执行（关中断 → 翻转 → 开中断），
 * 或者接受偶尔丢失一次翻转（本课的呼吸灯场景无所谓）。
 * 第 5 课讲中断时会回来填这个坑。 */
void gpio_toggle(GPIO_TypeDef *port, uint8_t pin)
{
    port->ODR ^= (1UL << pin);
}

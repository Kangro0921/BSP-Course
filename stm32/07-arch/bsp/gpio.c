/* =====================================================================
 * gpio.c — GPIO 芯片级驱动实现（v2）
 * ===================================================================== */
#include "gpio.h"

/* ---- 时钟使能：查表把端口指针翻译成 APB2ENR 的位 ---- */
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

/* ---- 模式配置：CRL 管引脚 0~7，CRH 管引脚 8~15，每引脚 4 位 ---- */
void gpio_init(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode)
{
    volatile uint32_t *cr = (pin < 8) ? &port->CRL : &port->CRH;
    uint32_t shift = (uint32_t)(pin % 8) * 4;

    /* 写入低 4 位（INPUT_PU/PD 的枚举值第 4 位只是软件标记）*/
    *cr &= ~(0xFUL << shift);
    *cr |=  ((uint32_t)mode & 0xFUL) << shift;

    /* 上拉/下拉：由 ODR 对应位决定方向（RM0008 输入模式规定）*/
    if (mode == GPIO_MODE_INPUT_PU) {
        port->ODR |= (1UL << pin);      /* ODR=1 → 上拉 */
    } else if (mode == GPIO_MODE_INPUT_PD) {
        port->ODR &= ~(1UL << pin);     /* ODR=0 → 下拉 */
    }
}

/* ---- 原子写：BSRR 低 16 位写 1 置位（高），高 16 位写 1 复位（低）---- */
void gpio_write(GPIO_TypeDef *port, uint8_t pin, uint8_t value)
{
    if (value) {
        port->BSRR = (1UL << pin);
    } else {
        port->BSRR = (1UL << (16 + pin));
    }
}

/* ---- 读：IDR 的对应位即引脚当前电平 ---- */
uint8_t gpio_read(GPIO_TypeDef *port, uint8_t pin)
{
    return (uint8_t)((port->IDR >> pin) & 1UL);
}

/* ---- 翻转：读 ODR → 异或 → 写回（非原子，中断场景需临界区）---- */
void gpio_toggle(GPIO_TypeDef *port, uint8_t pin)
{
    port->ODR ^= (1UL << pin);
}

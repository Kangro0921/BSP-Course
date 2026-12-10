/* =====================================================================
 * gpio.h — GPIO 芯片级驱动接口（第 2 课）
 *
 * 设计技巧：gpio_mode_t 的枚举值 = 直接写进 CRL/CRH 的 4 位配置
 *   [3:2] = CNF   [1:0] = MODE
 * "枚举值即寄存器值"，gpio_init() 里不需要再做任何翻译。
 * ===================================================================== */
#ifndef GPIO_H
#define GPIO_H

#include "stm32f103.h"

typedef enum {
    GPIO_MODE_INPUT_ANALOG  = 0x0,  /* 00,00 模拟输入（ADC 用）          */
    GPIO_MODE_INPUT_FLOAT   = 0x4,  /* 01,00 浮空输入（读按键）          */
    GPIO_MODE_INPUT_PU      = 0x8,  /* 10,00 上拉输入（须配 ODR=1）      */
    GPIO_MODE_OUTPUT_PP_2M  = 0x2,  /* 00,10 推挽输出 2MHz（最常用）     */
    GPIO_MODE_OUTPUT_PP_50M = 0x3,  /* 00,11 推挽输出 50MHz              */
    GPIO_MODE_OUTPUT_OD_2M  = 0x6,  /* 01,10 开漏输出 2MHz（I2C 用）     */
    GPIO_MODE_AF_PP_2M      = 0xA,  /* 10,10 复用推挽 2MHz（串口 TX 用） */
} gpio_mode_t;

/* 打开某个 GPIO 端口的时钟（内部查表映射到 APB2ENR 的位）*/
void gpio_clock_enable(GPIO_TypeDef *port);

/* 配置引脚模式（内部自动选 CRL 还是 CRH）*/
void gpio_init(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode);

/* 原子写引脚：走 BSRR，不影响同端口其他引脚 */
void gpio_write(GPIO_TypeDef *port, uint8_t pin, uint8_t value);

/* 读引脚电平（0 或 1）*/
uint8_t gpio_read(GPIO_TypeDef *port, uint8_t pin);

/* 翻转引脚（读 ODR-异或-写回，注意：非原子，见 gpio.c 注释）*/
void gpio_toggle(GPIO_TypeDef *port, uint8_t pin);

#endif /* GPIO_H */

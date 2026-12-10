/* =====================================================================
 * exti.h — 外部中断驱动接口（第 5 课）
 *
 * 把一个 GPIO 引脚路由到 EXTI 线并使能 NVIC 中断。
 * 中断服务函数由用户在 main.c 里定义（覆盖 startup 的弱定义），
 * 命名必须与向量表一字不差：EXTI0_IRQHandler / EXTI4_IRQHandler /
 * EXTI9_5_IRQHandler / EXTI15_10_IRQHandler。
 * ===================================================================== */
#ifndef EXTI_H
#define EXTI_H

#include "stm32f103.h"

typedef enum {
    EXTI_TRIGGER_RISING,     /* 上升沿触发（按下 = 变高）*/
    EXTI_TRIGGER_FALLING,    /* 下降沿触发（按下 = 变低）*/
    EXTI_TRIGGER_BOTH,       /* 双边沿触发               */
} exti_trigger_t;

void exti_init(GPIO_TypeDef *port, uint8_t pin, exti_trigger_t trig);

#endif /* EXTI_H */

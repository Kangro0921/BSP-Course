/* =====================================================================
 * systick.h — 系统滴答定时器接口（第 6 课）
 *
 * 产生 1ms 全局节拍：这是 RTOS 心跳的前身，
 * 也是 delay_ms/uptime 等所有"时间"概念的源头。
 * ===================================================================== */
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

void systick_init(void);          /* 配置 1ms 节拍并启动中断 */
uint32_t systick_ms(void);        /* 读全局毫秒计数（开机以来）*/
void delay_ms(uint32_t ms);       /* 基于节拍的延时（取代 busy_delay）*/

#endif /* SYSTICK_H */

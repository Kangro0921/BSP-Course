/* =====================================================================
 * led.h — 板级 LED 驱动接口（第 2 课）
 *
 * 应用层看到的是"灯"，不是"引脚"——极性、端口、引脚号全部隐藏。
 * ===================================================================== */
#ifndef LED_H
#define LED_H

#include <stdint.h>

void led_init(void);          /* 开时钟 + 配置两个引脚 + 默认全灭 */
void led0_set(uint8_t on);    /* 1 = 亮，0 = 灭（极性由 board.h 决定）*/
void led1_set(uint8_t on);
void led0_toggle(void);
void led1_toggle(void);

#endif /* LED_H */

/* =====================================================================
 * board.h — 板级配置头文件（v2：LED + 按键）
 *
 * 职责：把"芯片资源"翻译成"这块板上的实物"。
 * 它是整个 BSP 里唯一描述"我的板子长什么样"的文件。
 * 换一块板子 = 只改这个文件。
 * ===================================================================== */
#ifndef BOARD_H
#define BOARD_H

/* ---- 板载 LED（2026-12-09 用扫描固件实测锁定）----
 * 板子：正点原子 STM32F103ZET6（精英/战舰板）
 * LED 低电平点亮：阳极接 3.3V，阴极经限流电阻接引脚 */
#define LED0_PORT        GPIOB
#define LED0_PIN         5      /* LED0 = PB5，红色 */
#define LED0_ACTIVE_LOW  1      /* 1 = 低电平点亮   */

#define LED1_PORT        GPIOE
#define LED1_PIN         5      /* LED1 = PE5，绿色 */
#define LED1_ACTIVE_LOW  1      /* 1 = 低电平点亮   */

/* ---- 板载按键（按精英/战舰板标准设计，上板时如不符请核对原理图，
 *      并用第 2 课的"节奏编码诊断法"验证）----
 * KEY0/KEY1/KEY2：按下 = 低（板载上拉），接 PE4/PE3/PE2
 * WK_UP：按下 = 高（板载下拉），接 PA0 —— 第 5 课 EXTI 实验主角 */
#define KEY_WKUP_PORT        GPIOA
#define KEY_WKUP_PIN         0
#define KEY_WKUP_ACTIVE_HIGH 1    /* 按下 = 高电平 */

/* ---- 串口（第 4 课主角）----
 * USART1 接板载 CH340 USB 转串口（USB_232 口， jumper 帽连 PA9/PA10），
 * 插 USB 线后在电脑上是虚拟 COM 口，115200-8-N-1 */
#define UART1_BAUD   115200UL

#endif /* BOARD_H */

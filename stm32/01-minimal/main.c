/* =====================================================================
 * main.c — 裸机 BSP 第 1 课：寄存器级点灯（LED 扫描版）
 *
 * 硬件：你的开发板 = STM32F103ZET6（高密度，144 脚，
 *       512KB Flash / 64KB RAM，Cortex-M3）
 *
 * 问题：ZET6 开发板五花八门（正点原子/普中/野火……），
 *       板载 LED 接的引脚各不相同，例如：
 *         正点原子精英/战舰板： LED0=PB5, LED1=PE5
 *         正点原子 Mini 板：    LED0=PA8, LED1=PD2
 *         蓝pill 最小系统板：   LED=PC13
 *
 * 方案：把 5 个常见引脚全部配成推挽输出，一起电平翻转。
 *       无论 LED 接在其中哪个脚（低电平点亮还是高电平点亮都一样），
 *       都会跟着闪 —— 哪个灯闪，它就接在哪个脚上！
 *       第 2 课再把这个结论固化成干净的 gpio 驱动。
 * ===================================================================== */
#include <stdint.h>

/* ---------------------------------------------------------------------
 * 1. 外设地址：芯片手册里每个外设都挂在总线的固定地址上
 * --------------------------------------------------------------------- */
#define PERIPH_BASE       0x40000000UL
#define APB2PERIPH_BASE   (PERIPH_BASE + 0x00010000UL)   /* 0x40010000 */

#define GPIOA_BASE        (APB2PERIPH_BASE + 0x00000800UL)  /* 0x40010800 */
#define GPIOB_BASE        (APB2PERIPH_BASE + 0x00000C00UL)  /* 0x40010C00 */
#define GPIOC_BASE        (APB2PERIPH_BASE + 0x00001000UL)  /* 0x40011000 */
#define GPIOD_BASE        (APB2PERIPH_BASE + 0x00001400UL)  /* 0x40011400 */
#define GPIOE_BASE        (APB2PERIPH_BASE + 0x00001800UL)  /* 0x40011800 */
#define RCC_BASE          (PERIPH_BASE + 0x00021000UL)      /* 0x40021000 */

/* ---------------------------------------------------------------------
 * 2. 用结构体描述寄存器组 —— 这正是 CMSIS 头文件干的事。
 * volatile：这些内存会被硬件悄悄改变，禁止编译器优化掉任何读写。
 * --------------------------------------------------------------------- */
typedef struct {
    volatile uint32_t CRL;    /* 0x00 低 8 个引脚配置（每引脚占 4 位）*/
    volatile uint32_t CRH;    /* 0x04 高 8 个引脚配置                 */
    volatile uint32_t IDR;    /* 0x08 输入数据（读引脚电平）          */
    volatile uint32_t ODR;    /* 0x0C 输出数据                        */
    volatile uint32_t BSRR;   /* 0x10 原子置位/复位（写 1 生效）      */
    volatile uint32_t BRR;    /* 0x14 原子复位                        */
    volatile uint32_t LCKR;   /* 0x18 配置锁                          */
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR;         /* 0x00 时钟控制                      */
    volatile uint32_t CFGR;       /* 0x04 时钟源选择与分频              */
    volatile uint32_t CIR;        /* 0x08 时钟中断                      */
    volatile uint32_t APB2RSTR;   /* 0x0C APB2 外设复位                 */
    volatile uint32_t APB1RSTR;   /* 0x10 APB1 外设复位                 */
    volatile uint32_t AHBENR;     /* 0x14 AHB 时钟使能                  */
    volatile uint32_t APB2ENR;    /* 0x18 APB2 时钟使能 ← 开的就是它    */
    volatile uint32_t APB1ENR;    /* 0x1C APB1 时钟使能                 */
    volatile uint32_t BDCR;       /* 0x20 备份域控制                    */
    volatile uint32_t CSR;        /* 0x24 控制/状态                     */
} RCC_TypeDef;

#define GPIOA   ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB   ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC   ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD   ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE   ((GPIO_TypeDef *) GPIOE_BASE)
#define RCC     ((RCC_TypeDef *) RCC_BASE)

/* APB2ENR 的 GPIO 时钟门控位（查 RM0008 手册 RCC 章）：
 *   bit2=IOPAEN bit3=IOPBEN bit4=IOPCEN bit5=IOPDEN bit6=IOPEEN
 * STM32 默认关闭所有外设时钟以省电——用任何外设前必须先开时钟！ */
#define RCC_APB2ENR_GPIO_ALL  ((1UL << 2) | (1UL << 3) | (1UL << 4) | \
                               (1UL << 5) | (1UL << 6))

/* ---------------------------------------------------------------------
 * 3. 候选 LED 引脚清单
 * cr = 该引脚所在的配置寄存器（CRL 管引脚0~7，CRH 管引脚8~15）
 * shift = 该引脚 4 位配置域在寄存器里的起始位
 * --------------------------------------------------------------------- */
typedef struct {
    GPIO_TypeDef        *port;   /* 挂在哪个 GPIO 口 */
    volatile uint32_t   *cr;     /* CRL 还是 CRH */
    uint32_t             shift;  /* 配置域起始位 */
} led_desc_t;

static const led_desc_t leds[] = {
    { GPIOA, &GPIOA->CRH,  0 },   /* PA8  （引脚8 → CRH 第 0 位起）     */
    { GPIOB, &GPIOB->CRL, 20 },   /* PB5  （引脚5 → CRL 第 20 位起）    */
    { GPIOC, &GPIOC->CRH, 20 },   /* PC13 （引脚13 → CRH 第 20 位起）   */
    { GPIOD, &GPIOD->CRL,  8 },   /* PD2  （引脚2 → CRL 第 8 位起）     */
    { GPIOE, &GPIOE->CRL, 20 },   /* PE5  （引脚5 → CRL 第 20 位起）    */
};

/* 由配置域起始位算出 ODR 里的位号：shift/4 得到口内编号 0~7，
 * 若在 CRH 里则 +8。用法：odr_mask = 1UL << pin_no(desc) */
static uint32_t pin_no(const led_desc_t *d)
{
    return d->shift / 4 + (d->cr == &d->port->CRH ? 8 : 0);
}

/* 简单延时：参数是 volatile，循环不会被优化掉 */
static void busy_delay(volatile uint32_t count)
{
    while (count--) {
        __asm__ volatile ("nop");
    }
}

int main(void)
{
    /* 1. 打开 GPIOA~E 的时钟（时钟门控）*/
    RCC->APB2ENR |= RCC_APB2ENR_GPIO_ALL;

    /* 2. 把每个候选引脚配成推挽输出 2MHz：
     *    每引脚 4 位：[3:2] CNF=00 推挽  [1:0] MODE=10 输出 2MHz
     *    套路固定：先清出空地（&= ~0xF），再写入新值（|= 0x2）*/
    for (uint32_t i = 0; i < sizeof(leds) / sizeof(leds[0]); i++) {
        const led_desc_t *d = &leds[i];
        *d->cr &= ~(0xFUL << d->shift);
        *d->cr |=  (0x2UL << d->shift);
    }

    /* 3. 五个脚一起电平翻转（异或翻转 = 每次读出取反写回）。
     *    不管 LED 是接 3.3V（低电平亮）还是接 GND（高电平亮），
     *    都会在两个相位里亮起来 —— 看哪个灯闪！*/
    for (;;) {
        for (uint32_t i = 0; i < sizeof(leds) / sizeof(leds[0]); i++) {
            leds[i].port->ODR ^= (1UL << pin_no(&leds[i]));
        }
        busy_delay(300000);
    }
}

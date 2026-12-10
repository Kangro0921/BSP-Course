/* =====================================================================
 * main.c — LED 引脚诊断第 2 弹：按端口全脚扫描
 *
 * 背景：候选 PA8/PC13/PD2/PE5 都不是绿灯，但第 1 课扫描时绿灯亮过。
 * 方法：GPIOA~E 全部引脚按端口分组翻转（SWD 的 PA13/PA14 必须排除！）：
 *   第 1 组：PA 全部脚   闪 1 下
 *   第 2 组：PB 全部脚   闪 2 下（红灯 PB5 会亮，预期内）
 *   第 3 组：PC 全部脚   闪 3 下
 *   第 4 组：PD 全部脚   闪 4 下
 *   第 5 组：PE 全部脚   闪 5 下 → 长停顿，循环
 * 绿灯在第几组亮 → 它在哪个端口！
 * ===================================================================== */
#include <stdint.h>

#define PERIPH_BASE       0x40000000UL
#define APB2PERIPH_BASE   (PERIPH_BASE + 0x00010000UL)
#define AHBPERIPH_BASE    (PERIPH_BASE + 0x00020000UL)

#define GPIOA_BASE        (APB2PERIPH_BASE + 0x00000800UL)
#define GPIOB_BASE        (APB2PERIPH_BASE + 0x00000C00UL)
#define GPIOC_BASE        (APB2PERIPH_BASE + 0x00001000UL)
#define GPIOD_BASE        (APB2PERIPH_BASE + 0x00001400UL)
#define GPIOE_BASE        (APB2PERIPH_BASE + 0x00001800UL)
#define RCC_BASE          (PERIPH_BASE    + 0x00021000UL)

typedef struct {
    volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR;
} GPIO_TypeDef;
typedef struct {
    volatile uint32_t CR, CFGR, CIR, APB2RSTR, APB1RSTR,
                     AHBENR, APB2ENR, APB1ENR, BDCR, CSR;
} RCC_TypeDef;

#define GPIOA ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE ((GPIO_TypeDef *) GPIOE_BASE)
#define RCC   ((RCC_TypeDef *) RCC_BASE)

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      mask;    /* 本组要驱动的引脚位图 */
    uint8_t       count;   /* 节奏编码：本组闪烁次数 */
} group_t;

/* PA 排除 bit13(SWDIO)、bit14(SWCLK) —— 动了它们调试连接就断了！ */
#define SWD_MASK  ((1UL << 13) | (1UL << 14))

static const group_t groups[] = {
    { GPIOA, (uint16_t)(0xFFFF & ~SWD_MASK), 1 },   /* 第 1 组：PA 闪 1 下 */
    { GPIOB, 0xFFFF, 2 },                           /* 第 2 组：PB 闪 2 下 */
    { GPIOC, 0xFFFF, 3 },                           /* 第 3 组：PC 闪 3 下 */
    { GPIOD, 0xFFFF, 4 },                           /* 第 4 组：PD 闪 4 下 */
    { GPIOE, 0xFFFF, 5 },                           /* 第 5 组：PE 闪 5 下 */
};
#define N_GROUPS (sizeof(groups) / sizeof(groups[0]))

static void busy_delay(volatile uint32_t n)
{
    while (n--) {
        __asm__ volatile ("nop");
    }
}

/* 配置一个端口：mask 里每个引脚都设为推挽输出 2MHz，先清后写 */
static void group_config(const group_t *g)
{
    for (uint32_t b = 0; b < 16; b++) {
        if (!(g->mask & (1UL << b))) continue;
        volatile uint32_t *cr = (b < 8) ? &g->port->CRL : &g->port->CRH;
        uint32_t shift = (b % 8) * 4;
        *cr &= ~(0xFUL << shift);
        *cr |=  (0x2UL << shift);
    }
    g->port->BSRR = g->mask;    /* 全部置高 = 全灭 */
}

int main(void)
{
    /* 开 GPIOA~E 五个端口时钟（bit2~6 = 0x7C）*/
    RCC->APB2ENR |= 0x7CUL;

    for (uint32_t i = 0; i < N_GROUPS; i++) {
        group_config(&groups[i]);
    }

    for (;;) {
        for (uint32_t k = 0; k < N_GROUPS; k++) {
            const group_t *g = &groups[k];
            for (uint32_t i = 0; i < g->count; i++) {
                g->port->BSRR = (uint32_t)(g->mask << 16);  /* 全组复位 → 全亮 */
                busy_delay(250000);
                g->port->BSRR = g->mask;                    /* 全组置位 → 全灭 */
                busy_delay(250000);
            }
            busy_delay(1500000);                            /* 组间停顿 */
            if (k == N_GROUPS - 1)
                busy_delay(3000000);                        /* 一轮结束长停顿 */
        }
    }
}

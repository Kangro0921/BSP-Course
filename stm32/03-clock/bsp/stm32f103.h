/* =====================================================================
 * stm32f103.h — 芯片层头文件（第 2 课）
 *
 * 相当于 ST 官方 CMSIS 头文件（stm32f103xe.h）的精简版。
 * 职责：定义"这颗芯片有什么" —— 与具体哪块板子无关。
 * 换芯片只改这里，上层驱动和应用一行不动。
 * ===================================================================== */
#ifndef STM32F103_H
#define STM32F103_H

#include <stdint.h>

/* ---------------- 总线与外设基地址（RM0008 手册存储器映射）------- */
#define PERIPH_BASE       0x40000000UL
#define APB2PERIPH_BASE   (PERIPH_BASE + 0x00010000UL)
#define AHBPERIPH_BASE    (PERIPH_BASE + 0x00020000UL)

#define GPIOA_BASE        (APB2PERIPH_BASE + 0x00000800UL)  /* 0x40010800 */
#define GPIOB_BASE        (APB2PERIPH_BASE + 0x00000C00UL)  /* 0x40010C00 */
#define GPIOC_BASE        (APB2PERIPH_BASE + 0x00001000UL)  /* 0x40011000 */
#define GPIOD_BASE        (APB2PERIPH_BASE + 0x00001400UL)  /* 0x40011400 */
#define GPIOE_BASE        (APB2PERIPH_BASE + 0x00001800UL)  /* 0x40011800 */
#define RCC_BASE          (AHBPERIPH_BASE  + 0x00001000UL)  /* 0x40021000 */

/* ---------------- GPIO 寄存器组（结构体字段顺序 = 偏移量顺序）---- */
typedef struct {
    volatile uint32_t CRL;    /* 0x00 引脚 0~7  配置，每引脚 4 位     */
    volatile uint32_t CRH;    /* 0x04 引脚 8~15 配置                 */
    volatile uint32_t IDR;    /* 0x08 输入数据（读引脚电平）         */
    volatile uint32_t ODR;    /* 0x0C 输出数据                       */
    volatile uint32_t BSRR;   /* 0x10 原子置位/复位（写 1 生效）     */
    volatile uint32_t BRR;    /* 0x14 原子复位                       */
    volatile uint32_t LCKR;   /* 0x18 配置锁                         */
} GPIO_TypeDef;

/* ---------------- RCC 寄存器组（字段顺序 = 偏移 0x00~0x24）------- */
typedef struct {
    volatile uint32_t CR;         /* 0x00 时钟控制                  */
    volatile uint32_t CFGR;       /* 0x04 时钟源/分频               */
    volatile uint32_t CIR;        /* 0x08 时钟中断                  */
    volatile uint32_t APB2RSTR;   /* 0x0C APB2 外设复位             */
    volatile uint32_t APB1RSTR;   /* 0x10 APB1 外设复位             */
    volatile uint32_t AHBENR;     /* 0x14 AHB 时钟使能              */
    volatile uint32_t APB2ENR;    /* 0x18 APB2 时钟使能             */
    volatile uint32_t APB1ENR;    /* 0x1C APB1 时钟使能             */
    volatile uint32_t BDCR;       /* 0x20 备份域控制                */
    volatile uint32_t CSR;        /* 0x24 控制/状态                 */
} RCC_TypeDef;

#define GPIOA ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE ((GPIO_TypeDef *) GPIOE_BASE)
#define RCC   ((RCC_TypeDef *) RCC_BASE)

/* RCC->APB2ENR 的 GPIO 时钟门控位（查 RM0008 RCC 章）
 * 位序号规律：AFIO=0，GPIOA=1，GPIOB=2……GPIOG=7 */
#define RCC_APB2ENR_IOPAEN  (1UL << 2)
#define RCC_APB2ENR_IOPBEN  (1UL << 3)
#define RCC_APB2ENR_IOPCEN  (1UL << 4)
#define RCC_APB2ENR_IOPDEN  (1UL << 5)
#define RCC_APB2ENR_IOPEEN  (1UL << 6)

/* ---- 第 3 课新增：RCC 时钟切换相关位（查 RM0008 RCC 章）---- */
/* RCC->CR：时钟开关与就绪标志 */
#define RCC_CR_HSEON        (1UL << 16)   /* 外部高速晶振开        */
#define RCC_CR_HSERDY       (1UL << 17)   /* 外部晶振稳定就绪      */
#define RCC_CR_PLLON        (1UL << 24)   /* 锁相环开              */
#define RCC_CR_PLLRDY       (1UL << 25)   /* 锁相环锁定            */

/* RCC->CFGR：时钟源选择 / 分频 / PLL 倍频 */
#define RCC_CFGR_SW_PLL       (2UL << 0)  /* SYSCLK 选择 = PLL     */
#define RCC_CFGR_SWS          (3UL << 2)  /* SWS 状态位掩码（bit3:2）*/
#define RCC_CFGR_SWS_PLL      (2UL << 2)  /* SYSCLK 已切换完成的状态 */
#define RCC_CFGR_HPRE_DIV1    (0UL << 4)  /* AHB  分频 = /1        */
#define RCC_CFGR_PPRE1_DIV2   (4UL << 8)  /* APB1 分频 = /2（上限36M）*/
#define RCC_CFGR_PPRE2_DIV1   (0UL << 11) /* APB2 分频 = /1        */
#define RCC_CFGR_PLLSRC_HSE   (1UL << 16) /* PLL 输入 = HSE（外部晶振）*/
#define RCC_CFGR_PLLMULL9     (7UL << 18) /* PLL 倍频 = ×9         */

/* ---- FLASH 控制器（0x40022000）：72MHz 必须配等待周期 ---- */
#define FLASH_BASE          (AHBPERIPH_BASE + 0x00002000UL)

typedef struct {
    volatile uint32_t ACR;       /* 0x00 访问控制：等待周期 + 预取  */
    volatile uint32_t KEYR;      /* 0x04 解锁密钥                   */
    volatile uint32_t OPTKEYR;   /* 0x08 选项字节解锁               */
    volatile uint32_t SR;        /* 0x0C 状态                       */
    volatile uint32_t CR;        /* 0x10 控制                       */
    volatile uint32_t AR;        /* 0x14 地址                       */
    volatile uint32_t RESERVED;  /* 0x18 保留                       */
    volatile uint32_t OBR;       /* 0x1C 选项字节                   */
    volatile uint32_t WRPR;      /* 0x20 写保护                     */
} FLASH_TypeDef;

#define FLASH ((FLASH_TypeDef *) FLASH_BASE)

#define FLASH_ACR_PRFTBE      (1UL << 4)  /* 预取缓冲使能             */
#define FLASH_ACR_LATENCY_2   (2UL << 0)  /* 等待周期 = 2（72MHz 必须）*/

#endif /* STM32F103_H */

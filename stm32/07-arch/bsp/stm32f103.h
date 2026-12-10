/* =====================================================================
 * stm32f103.h — 芯片层头文件（全外设版 v2，第 4~7 课共用）
 *
 * 相当于 ST 官方 CMSIS 头文件（stm32f103xe.h）的精简版。
 * 职责：定义"这颗芯片有什么" —— 与具体哪块板子无关。
 * 本版新增：USART1 / AFIO / EXTI / NVIC / SysTick / FLASH / 中断号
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
#define FLASH_BASE        (AHBPERIPH_BASE  + 0x00002000UL)  /* 0x40022000 */
#define USART1_BASE       (APB2PERIPH_BASE + 0x00003800UL)  /* 0x40013800 */
#define EXTI_BASE         (APB2PERIPH_BASE + 0x00000400UL)  /* 0x40010400 */
#define AFIO_BASE         APB2PERIPH_BASE                   /* 0x40010000 */

/* ---------------- GPIO 寄存器组（字段顺序 = 偏移量顺序）-------- */
typedef struct {
    volatile uint32_t CRL;    /* 0x00 引脚 0~7  配置，每引脚 4 位     */
    volatile uint32_t CRH;    /* 0x04 引脚 8~15 配置                 */
    volatile uint32_t IDR;    /* 0x08 输入数据（读引脚电平）         */
    volatile uint32_t ODR;    /* 0x0C 输出数据                       */
    volatile uint32_t BSRR;   /* 0x10 原子置位/复位（写 1 生效）     */
    volatile uint32_t BRR;    /* 0x14 原子复位                       */
    volatile uint32_t LCKR;   /* 0x18 配置锁                         */
} GPIO_TypeDef;

/* ---------------- RCC 寄存器组 ---------------- */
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

/* ---------------- FLASH 控制器（72MHz 必须配等待周期）---------- */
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

/* ---------------- USART1（第 4 课主角）-------------------------- */
typedef struct {
    volatile uint32_t SR;     /* 0x00 状态：TXE/TC/RXNE 在这         */
    volatile uint32_t DR;     /* 0x04 数据：读写都是它               */
    volatile uint32_t BRR;    /* 0x08 波特率：12.4 位定点数          */
    volatile uint32_t CR1;    /* 0x0C 控制 1：UE/TE/RE/中断使能      */
    volatile uint32_t CR2;    /* 0x10 控制 2                         */
    volatile uint32_t CR3;    /* 0x14 控制 3                         */
    volatile uint32_t GTPR;   /* 0x18 保护时间/预分频                */
} USART_TypeDef;

/* ---------------- AFIO：引脚复用与 EXTI 路由（F1 特色）---------- */
typedef struct {
    volatile uint32_t EVCR;       /* 0x00 事件输出                   */
    volatile uint32_t MAPR;       /* 0x04 复用重映射                 */
    volatile uint32_t EXTICR[4];  /* 0x08 EXTI0~15 的端口路由表      */
    volatile uint32_t RESERVED;   /* 0x18 保留                       */
    volatile uint32_t MAPR2;      /* 0x1C 复用重映射 2               */
} AFIO_TypeDef;

/* ---------------- EXTI：外部中断控制器 -------------------------- */
typedef struct {
    volatile uint32_t IMR;    /* 0x00 中断屏蔽（1=不屏蔽）           */
    volatile uint32_t EMR;    /* 0x04 事件屏蔽                       */
    volatile uint32_t RTSR;   /* 0x08 上升沿触发选择                 */
    volatile uint32_t FTSR;   /* 0x0C 下降沿触发选择                 */
    volatile uint32_t SWIER;  /* 0x10 软件触发                       */
    volatile uint32_t PR;     /* 0x14 挂起标志（写 1 清除！）        */
} EXTI_TypeDef;

/* ---------------- NVIC（Cortex-M 内核外设，地址固定）------------ */
typedef struct {
    volatile uint32_t ISER[8];   /* 0xE000E100 中断使能（写 1 使能）*/
    volatile uint32_t ICER[8];   /* 中断除能                         */
    volatile uint32_t ISPR[8];   /* 挂起（软件触发）                 */
    volatile uint32_t ICPR[8];   /* 清挂起                           */
    volatile uint32_t IABR[8];   /* 活跃状态（只读）                 */
    volatile uint32_t IPR[59];   /* 0xE000E400 优先级（F1 用高 4 位）*/
} NVIC_TypeDef;

/* ---------------- SysTick（Cortex-M 内置 24 位倒计时器）--------- */
typedef struct {
    volatile uint32_t CTRL;    /* 0x00 控制/状态                    */
    volatile uint32_t LOAD;    /* 0x04 重装值（数到 0 重装）        */
    volatile uint32_t VAL;     /* 0x08 当前计数值                   */
    volatile uint32_t CALIB;   /* 0x0C 校准（只读）                 */
} SysTick_TypeDef;

/* ---------------- 外设实例指针 ---------------------------------- */
#define GPIOA  ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB  ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC  ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD  ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE  ((GPIO_TypeDef *) GPIOE_BASE)
#define RCC    ((RCC_TypeDef *) RCC_BASE)
#define FLASH  ((FLASH_TypeDef *) FLASH_BASE)
#define USART1 ((USART_TypeDef *) USART1_BASE)
#define AFIO   ((AFIO_TypeDef *) AFIO_BASE)
#define EXTI   ((EXTI_TypeDef *) EXTI_BASE)
#define NVIC   ((NVIC_TypeDef *) 0xE000E100UL)   /* 内核外设，固定地址 */
#define SYSTICK ((SysTick_TypeDef *) 0xE000E010UL)

/* ---------------- RCC 时钟门控位 -------------------------------- */
/* APB2ENR 位序：AFIO=0，GPIOA=1……GPIOG=7，USART1=13 */
#define RCC_APB2ENR_AFIOEN     (1UL << 0)
#define RCC_APB2ENR_IOPAEN     (1UL << 2)
#define RCC_APB2ENR_IOPBEN     (1UL << 3)
#define RCC_APB2ENR_IOPCEN     (1UL << 4)
#define RCC_APB2ENR_IOPDEN     (1UL << 5)
#define RCC_APB2ENR_IOPEEN     (1UL << 6)
#define RCC_APB2ENR_USART1EN   (1UL << 13)

/* ---- RCC->CR：时钟开关与就绪标志 ---- */
#define RCC_CR_HSEON        (1UL << 16)
#define RCC_CR_HSERDY       (1UL << 17)
#define RCC_CR_PLLON        (1UL << 24)
#define RCC_CR_PLLRDY       (1UL << 25)

/* ---- RCC->CFGR：时钟源 / 分频 / 倍频 ---- */
#define RCC_CFGR_SW_PLL       (2UL << 0)
#define RCC_CFGR_SWS          (3UL << 2)
#define RCC_CFGR_SWS_PLL      (2UL << 2)
#define RCC_CFGR_HPRE_DIV1    (0UL << 4)
#define RCC_CFGR_PPRE1_DIV2   (4UL << 8)
#define RCC_CFGR_PPRE2_DIV1   (0UL << 11)
#define RCC_CFGR_PLLSRC_HSE   (1UL << 16)
#define RCC_CFGR_PLLMULL9     (7UL << 18)

/* ---- FLASH->ACR ---- */
#define FLASH_ACR_PRFTBE      (1UL << 4)
#define FLASH_ACR_LATENCY_2   (2UL << 0)

/* ---- USART1 位定义（72MHz APB2 时钟）---- */
#define USART_SR_TXE      (1UL << 7)   /* 发送数据寄存器空，可写下一个 */
#define USART_SR_TC       (1UL << 6)   /* 发送完全结束（移位器也空了）  */
#define USART_SR_RXNE     (1UL << 5)   /* 收到一个字节，可读           */
#define USART_CR1_UE      (1UL << 13)  /* USART 总开关                 */
#define USART_CR1_TE      (1UL << 3)   /* 发送使能                     */
#define USART_CR1_RE      (1UL << 2)   /* 接收使能                     */
#define USART_CR1_RXNEIE  (1UL << 5)   /* RXNE 中断使能                */

/* ---- 中断号（IRQ 编号 = 向量表里的位置，第 5 课用）---- */
#define IRQ_EXTI0         6            /* EXTI 线 0（WK_UP 按键用）    */
#define IRQ_EXTI1         7
#define IRQ_EXTI2         8
#define IRQ_EXTI3         9
#define IRQ_EXTI4         10           /* EXTI 线 4（KEY0 备用）       */

/* ---- SysTick->CTRL 位定义（第 6 课）---- */
#define SYSTICK_CTRL_ENABLE     (1UL << 0)   /* 计数器启动            */
#define SYSTICK_CTRL_TICKINT    (1UL << 1)   /* 归零触发中断          */
#define SYSTICK_CTRL_CLKSOURCE  (1UL << 2)   /* 1 = HCLK；0 = HCLK/8  */
#define SYSTICK_CTRL_COUNTFLAG  (1UL << 16)  /* 计到 0 的标志（读自动清）*/

#endif /* STM32F103_H */

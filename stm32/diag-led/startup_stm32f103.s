/* =====================================================================
 * startup_stm32f103.s — 裸机 BSP 第 1 课：启动文件
 *
 * 芯片上电后 CPU 唯一做的"硬件动作"：
 *   1. 从地址 0x00000000（= flash 起点 0x08000000 的别名映射）取一个字
 *      → 装入 SP 寄存器（栈顶）
 *   2. 取下一个字 → 装入 PC（跳过去执行）
 * 向量表就是利用这个约定，把"栈顶 + 各处理函数地址"按固定顺序
 * 排在 flash 最前面。
 *
 * 本文件负责两件事：
 *   1. 提供向量表（.isr_vector 段，由链接脚本放到 flash 最前）
 *   2. 提供 Reset_Handler：搭好 C 运行环境后调用 main
 * ===================================================================== */

    .syntax unified
    .cpu    cortex-m3
    .thumb

/* =====================================================================
 * 第 1 部分：中断向量表
 * Cortex-M3 内核异常 15 个 + 外设中断（高密度 STM32F103ZET6 共 61 个）
 * 每个表项是一个 32 位地址，顺序由硬件架构规定，不能乱排！
 * ===================================================================== */
    .section .isr_vector, "a", %progbits
    .type   g_pfnVectors, %object
g_pfnVectors:
    .word   _estack                  /* [ 0] 初始栈顶（链接脚本定义）      */
    .word   Reset_Handler            /* [ 1] 复位 —— 上电后执行的第一段代码 */

    .word   NMI_Handler              /* [ 2] 不可屏蔽中断                   */
    .word   HardFault_Handler        /* [ 3] 硬错误（野指针/非法地址都进这）*/
    .word   MemManage_Handler        /* [ 4] 内存管理错误                   */
    .word   BusFault_Handler         /* [ 5] 总线错误                       */
    .word   UsageFault_Handler       /* [ 6] 用法错误                       */
    .word   0                        /* [ 7] 保留                           */
    .word   0                        /* [ 8] 保留                           */
    .word   0                        /* [ 9] 保留                           */
    .word   0                        /* [10] 保留                           */
    .word   SVC_Handler              /* [11] 系统服务调用                   */
    .word   DebugMon_Handler         /* [12] 调试监视                       */
    .word   0                        /* [13] 保留                           */
    .word   PendSV_Handler           /* [14] 可挂起服务（RTOS 任务切换用）  */
    .word   SysTick_Handler          /* [15] 系统滴答定时器                 */

    /* ---- 外设中断 IRQ0~60（F103 高密度），顺序见 RM0008 手册中断表 ---- */
    .word   WWDG_IRQHandler             /*  0 窗口看门狗                    */
    .word   PVD_IRQHandler              /*  1 电源电压检测                  */
    .word   TAMPER_IRQHandler           /*  2 篡改检测                      */
    .word   RTC_IRQHandler              /*  3 实时时钟                      */
    .word   FLASH_IRQHandler            /*  4 Flash                         */
    .word   RCC_IRQHandler              /*  5 RCC                           */
    .word   EXTI0_IRQHandler            /*  6 外部中断线 0                  */
    .word   EXTI1_IRQHandler            /*  7 外部中断线 1                  */
    .word   EXTI2_IRQHandler            /*  8 外部中断线 2                  */
    .word   EXTI3_IRQHandler            /*  9 外部中断线 3                  */
    .word   EXTI4_IRQHandler            /* 10 外部中断线 4                  */
    .word   DMA1_Channel1_IRQHandler    /* 11 DMA1 通道1                    */
    .word   DMA1_Channel2_IRQHandler    /* 12 DMA1 通道2                    */
    .word   DMA1_Channel3_IRQHandler    /* 13 DMA1 通道3                    */
    .word   DMA1_Channel4_IRQHandler    /* 14 DMA1 通道4                    */
    .word   DMA1_Channel5_IRQHandler    /* 15 DMA1 通道5                    */
    .word   DMA1_Channel6_IRQHandler    /* 16 DMA1 通道6                    */
    .word   DMA1_Channel7_IRQHandler    /* 17 DMA1 通道7                    */
    .word   ADC1_2_IRQHandler           /* 18 ADC                           */
    .word   USB_HP_CAN1_TX_IRQHandler   /* 19 USB 高优先级 / CAN1 发送      */
    .word   USB_LP_CAN1_RX0_IRQHandler  /* 20 USB 低优先级 / CAN1 接收0     */
    .word   CAN1_RX1_IRQHandler         /* 21 CAN1 接收1                    */
    .word   CAN1_SCE_IRQHandler         /* 22 CAN1 错误                     */
    .word   EXTI9_5_IRQHandler          /* 23 外部中断线 5~9（共用入口）    */
    .word   TIM1_BRK_IRQHandler         /* 24 高级定时器1 刹车              */
    .word   TIM1_UP_IRQHandler          /* 25 高级定时器1 更新              */
    .word   TIM1_TRG_COM_IRQHandler     /* 26 高级定时器1 触发/通信         */
    .word   TIM1_CC_IRQHandler          /* 27 高级定时器1 捕获比较          */
    .word   TIM2_IRQHandler             /* 28 通用定时器2                   */
    .word   TIM3_IRQHandler             /* 29 通用定时器3                   */
    .word   TIM4_IRQHandler             /* 30 通用定时器4                   */
    .word   I2C1_EV_IRQHandler          /* 31 I2C1 事件                     */
    .word   I2C1_ER_IRQHandler          /* 32 I2C1 错误                     */
    .word   I2C2_EV_IRQHandler          /* 33 I2C2 事件                     */
    .word   I2C2_ER_IRQHandler          /* 34 I2C2 错误                     */
    .word   SPI1_IRQHandler             /* 35 SPI1                          */
    .word   SPI2_IRQHandler             /* 36 SPI2                          */
    .word   USART1_IRQHandler           /* 37 串口1（第 4 课要用！）        */
    .word   USART2_IRQHandler           /* 38 串口2                         */
    .word   USART3_IRQHandler           /* 39 串口3                         */
    .word   EXTI15_10_IRQHandler        /* 40 外部中断线 10~15              */
    .word   RTC_Alarm_IRQHandler        /* 41 RTC 闹钟                      */
    .word   USBWakeUp_IRQHandler        /* 42 USB 唤醒                      */
    /* ---- 以下仅高密度型号有（C8 小芯片没有这些外设）---- */
    .word   TIM8_BRK_IRQHandler         /* 43 高级定时器8 刹车              */
    .word   TIM8_UP_IRQHandler          /* 44 高级定时器8 更新              */
    .word   TIM8_TRG_COM_IRQHandler     /* 45 高级定时器8 触发/通信         */
    .word   TIM8_CC_IRQHandler          /* 46 高级定时器8 捕获比较          */
    .word   ADC3_IRQHandler             /* 47 ADC3                          */
    .word   FSMC_IRQHandler             /* 48 FSMC（驱动 LCD 屏的总线！）    */
    .word   SDIO_IRQHandler             /* 49 SDIO                          */
    .word   TIM5_IRQHandler             /* 50 通用定时器5                   */
    .word   SPI3_IRQHandler             /* 51 SPI3                          */
    .word   UART4_IRQHandler            /* 52 串口4                         */
    .word   UART5_IRQHandler            /* 53 串口5                         */
    .word   TIM6_IRQHandler             /* 54 基本定时器6                   */
    .word   TIM7_IRQHandler             /* 55 基本定时器7                   */
    .word   DMA2_Channel1_IRQHandler    /* 56 DMA2 通道1                    */
    .word   DMA2_Channel2_IRQHandler    /* 57 DMA2 通道2                    */
    .word   DMA2_Channel3_IRQHandler    /* 58 DMA2 通道3                    */
    .word   DMA2_Channel4_IRQHandler    /* 59 DMA2 通道4                    */
    .word   DMA2_Channel5_IRQHandler    /* 60 DMA2 通道5                    */
    .size   g_pfnVectors, . - g_pfnVectors

/* =====================================================================
 * 第 2 部分：弱定义的默认处理函数
 * .weak = 弱符号：如果 C 代码里定义了同名函数，链接器就用 C 的；
 * 没有就用这里的默认值。这就是"用户可覆盖"的实现机制。
 *
 * 所有中断默认都指向 Default_Handler（死循环）——
 * 这也是为什么"使能了中断却没写处理函数"时程序会莫名卡死：
 * 其实是跳进了死循环，根本没回 main。
 * ===================================================================== */
    .section .text.Default_Handler, "ax", %progbits
    .type   Default_Handler, %function
    .thumb_func
Default_Handler:
    b   .                            /* 原地死循环，方便调试器停下看现场 */

/* 定义一个汇编宏，批量生成"弱别名" */
    .macro WEAK_DEFAULT handler
    .weak      \handler
    .thumb_set \handler, Default_Handler
    .endm

    WEAK_DEFAULT NMI_Handler
    WEAK_DEFAULT HardFault_Handler
    WEAK_DEFAULT MemManage_Handler
    WEAK_DEFAULT BusFault_Handler
    WEAK_DEFAULT UsageFault_Handler
    WEAK_DEFAULT SVC_Handler
    WEAK_DEFAULT DebugMon_Handler
    WEAK_DEFAULT PendSV_Handler
    WEAK_DEFAULT SysTick_Handler

    WEAK_DEFAULT WWDG_IRQHandler
    WEAK_DEFAULT PVD_IRQHandler
    WEAK_DEFAULT TAMPER_IRQHandler
    WEAK_DEFAULT RTC_IRQHandler
    WEAK_DEFAULT FLASH_IRQHandler
    WEAK_DEFAULT RCC_IRQHandler
    WEAK_DEFAULT EXTI0_IRQHandler
    WEAK_DEFAULT EXTI1_IRQHandler
    WEAK_DEFAULT EXTI2_IRQHandler
    WEAK_DEFAULT EXTI3_IRQHandler
    WEAK_DEFAULT EXTI4_IRQHandler
    WEAK_DEFAULT DMA1_Channel1_IRQHandler
    WEAK_DEFAULT DMA1_Channel2_IRQHandler
    WEAK_DEFAULT DMA1_Channel3_IRQHandler
    WEAK_DEFAULT DMA1_Channel4_IRQHandler
    WEAK_DEFAULT DMA1_Channel5_IRQHandler
    WEAK_DEFAULT DMA1_Channel6_IRQHandler
    WEAK_DEFAULT DMA1_Channel7_IRQHandler
    WEAK_DEFAULT ADC1_2_IRQHandler
    WEAK_DEFAULT USB_HP_CAN1_TX_IRQHandler
    WEAK_DEFAULT USB_LP_CAN1_RX0_IRQHandler
    WEAK_DEFAULT CAN1_RX1_IRQHandler
    WEAK_DEFAULT CAN1_SCE_IRQHandler
    WEAK_DEFAULT EXTI9_5_IRQHandler
    WEAK_DEFAULT TIM1_BRK_IRQHandler
    WEAK_DEFAULT TIM1_UP_IRQHandler
    WEAK_DEFAULT TIM1_TRG_COM_IRQHandler
    WEAK_DEFAULT TIM1_CC_IRQHandler
    WEAK_DEFAULT TIM2_IRQHandler
    WEAK_DEFAULT TIM3_IRQHandler
    WEAK_DEFAULT TIM4_IRQHandler
    WEAK_DEFAULT I2C1_EV_IRQHandler
    WEAK_DEFAULT I2C1_ER_IRQHandler
    WEAK_DEFAULT I2C2_EV_IRQHandler
    WEAK_DEFAULT I2C2_ER_IRQHandler
    WEAK_DEFAULT SPI1_IRQHandler
    WEAK_DEFAULT SPI2_IRQHandler
    WEAK_DEFAULT USART1_IRQHandler
    WEAK_DEFAULT USART2_IRQHandler
    WEAK_DEFAULT USART3_IRQHandler
    WEAK_DEFAULT EXTI15_10_IRQHandler
    WEAK_DEFAULT RTC_Alarm_IRQHandler
    WEAK_DEFAULT USBWakeUp_IRQHandler

    WEAK_DEFAULT TIM8_BRK_IRQHandler
    WEAK_DEFAULT TIM8_UP_IRQHandler
    WEAK_DEFAULT TIM8_TRG_COM_IRQHandler
    WEAK_DEFAULT TIM8_CC_IRQHandler
    WEAK_DEFAULT ADC3_IRQHandler
    WEAK_DEFAULT FSMC_IRQHandler
    WEAK_DEFAULT SDIO_IRQHandler
    WEAK_DEFAULT TIM5_IRQHandler
    WEAK_DEFAULT SPI3_IRQHandler
    WEAK_DEFAULT UART4_IRQHandler
    WEAK_DEFAULT UART5_IRQHandler
    WEAK_DEFAULT TIM6_IRQHandler
    WEAK_DEFAULT TIM7_IRQHandler
    WEAK_DEFAULT DMA2_Channel1_IRQHandler
    WEAK_DEFAULT DMA2_Channel2_IRQHandler
    WEAK_DEFAULT DMA2_Channel3_IRQHandler
    WEAK_DEFAULT DMA2_Channel4_IRQHandler
    WEAK_DEFAULT DMA2_Channel5_IRQHandler

/* =====================================================================
 * 第 3 部分：Reset_Handler —— 复位后执行的第一段代码
 * 任务：把 C 语言需要的运行环境搭好，再跳进 main
 * ===================================================================== */
    .section .text.Reset_Handler, "ax", %progbits
    .global Reset_Handler
    .type   Reset_Handler, %function
    .thumb_func
Reset_Handler:
    /* ---- 1. 初始化 .data 段：把初值从 flash 拷贝到 RAM ----
     * C 代码里写 "int x = 42;" 时：42 存在 flash（掉电不丢），
     * 而 x 本体在 RAM。刚上电的 RAM 内容是随机的，
     * 必须有人把 42 搬过去 —— 就是下面这几行。
     *   _sidata        = .data 在 flash 中的地址（LMA，源地址）
     *   _sdata/_edata  = .data 在 RAM 中的起止（VMA，目的地址）
     * （三个符号都由链接脚本 stm32f103.ld 定义）*/
    ldr  r0, =_sdata
    ldr  r1, =_edata
    ldr  r2, =_sidata
1:  cmp  r0, r1
    bhs  2f                          /* 拷完了就跳出去 */
    ldr  r3, [r2], #4                /* 取 flash 里的 4 字节，源指针后移 */
    str  r3, [r0], #4                /* 写进 RAM，目的指针后移 */
    b    1b
2:

    /* ---- 2. 清零 .bss 段 ----
     * C 标准规定：未初始化的全局/静态变量必须为 0。
     * 这个 0 不是天上掉下来的，是启动代码逐字写进去的。 */
    movs r0, #0
    ldr  r1, =_sbss
    ldr  r2, =_ebss
3:  cmp  r1, r2
    bhs  4f
    str  r0, [r1], #4
    b    3b
4:

    /* ---- 3. 进入 C 世界 ---- */
    bl   main

    /* main 如果 return 了，下面没有代码可去 —— 原地死循环 */
    b   .

    .size Reset_Handler, . - Reset_Handler

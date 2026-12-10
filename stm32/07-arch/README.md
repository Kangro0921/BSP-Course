# 07-arch — BSP 架构整合（阶段一收官）

这是整套裸机 BSP 的**发布版**：全部模块就位、目录即文档。

## 目录结构与职责

```
07-arch/
├── startup_stm32f103.s   启动文件：向量表 + Reset_Handler（地基，不动）
├── stm32f103.ld          链接脚本：内存地图（地基，不动）
├── Makefile              构建脚本：全部模块一键编译
├── main.c                应用层：只调用 BSP 接口讲"业务"
└── bsp/                  板级支持包
    ├── stm32f103.h       【芯片层】寄存器地址/结构体/位定义（换芯片改这）
    ├── rcc.c/.h          【芯片驱动】时钟树：HSE×9 → 72MHz
    ├── gpio.c/.h         【芯片驱动】GPIO 引脚控制
    ├── led.c/.h          【板级驱动】LED（极性适配）
    ├── uart.c/.h         【芯片驱动】USART1 + 迷你 printf
    ├── exti.c/.h         【芯片驱动】外部中断路由 + NVIC
    ├── systick.c/.h      【芯片驱动】1ms 全局节拍
    └── board.h           【板级配置】LED/按键/串口 参数（换板改这）
```

## 依赖规则（铁律）

```
main.c ──▶ led/uart/systick ──▶ gpio/exti/rcc ──▶ stm32f103.h
   │                                                    ▲
   └────────────────── board.h ─────────────────────────┘
   只允许上层调下层；board.h 只被驱动层引用，被所有层"查询"
```

## 移植三步曲（换一块板子）

1. 改 `board.h`：LED/按键引脚、极性、串口参数
2. 上板验证：LED 扫描法/节奏编码法（见 docs/day01-notes.md §悬案）
3. 应用层 main.c 零改动重编译

## 换一颗芯片（进阶）

1. 重写 `stm32f103.h`（新芯片的寄存器定义）
2. 重写 `gpio.c/rcc.c/...` 的实现，**接口签名不变**（上层无感）
3. `startup.s/.ld` 按新芯片重做
4. `board.h/main.c` 通常原样保留

## 阶段二的映射

这套分层在 ARM Linux BSP 里全部有对应物：

| 本 BSP | Linux 世界 |
|---|---|
| stm32f103.h 寄存器定义 | 设备树 .dts + 内核头文件 |
| gpio/uart 驱动 | 内核 pinctrl/serial 驱动 |
| board.h 板级配置 | 设备树里的板级节点 |
| main.c 应用 | 用户态程序 / init 进程 |

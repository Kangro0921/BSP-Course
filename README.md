# BSP 开发课程

从寄存器开始，亲手写一个完整的板级支持包（BSP）。
阶段一理解"机器"（STM32 裸机），阶段二理解"操作系统"（ARM Linux）。

> 📒 详细笔记在 `docs/`：`docs/day01-notes.md`（第 1-2 课）+ `docs/day02-notes.md`（第 3~7 课图解笔记，含全部思考题答案）

## 学习路线

### 阶段一：STM32 裸机 BSP

平台：**正点原子 STM32F103ZET6**（高密度，512KB Flash / 64KB RAM，实测 LED0=PB5 红、LED1=PE5 绿，低电平点亮）

- [x] **01-minimal** 最小工程：启动文件、链接脚本、上电到 main 全过程、寄存器点灯（LED 扫描版）
- [x] **02-gpio** GPIO 寄存器详解，BSP 分层驱动（stm32f103.h / gpio.c / led.c / board.h），红绿交替闪
- [x] **03-clock** 时钟树 RCC：HSE×9 超频 72MHz，含 8M/72M 对照实验
- [x] **04-uart** USART1 串口驱动 + 自制迷你 printf
- [x] **05-interrupt** NVIC/EXTI 外部中断体系（按键翻转 LED，弱符号覆盖实战）
- [x] **06-systick** SysTick 全局节拍（非阻塞心跳 + 抗回绕 delay_ms）
- [x] **07-arch** BSP 架构整合·阶段一收官（全模块 + 移植指南）

### 阶段二：ARM Linux BSP

- [ ] 08-boot-flow：Linux 启动全景：BootROM → SPL → U-Boot → Kernel → RootFS
- [ ] 09-uboot：U-Boot 原理与移植
- [ ] 10-device-tree：设备树
- [ ] 11-kernel：内核移植与 platform 驱动
- [ ] 12-buildroot：Buildroot 构建根文件系统

## 深造路线

毕业后去哪？见 **`docs/roadmap.md`** —— 阶段二（Linux BSP）细化 + RTOS / 驱动 / 应用纵深三条分支 + 节奏与自检表。

## 环境搭建（Windows）

1. **ARM 交叉编译工具链**（必装）
   下载 Arm GNU Toolchain（arm-none-eabi）：
   https://developer.arm.com/downloads/-/gnu-rm
   选 Windows 版（.exe 安装包或 .zip 均可），安装后把 `<安装目录>/bin` 加入 PATH。

   验证：`arm-none-eabi-gcc --version`

2. **make**（必装）
   任选其一：
   - 有 Chocolatey：`choco install make`
   - 有 MSYS2：`pacman -S make`
   - 都没有：下节课直接让我帮你装

   验证：`make --version`

3. **烧录 / 运行方式**（第 2 课前准备好其中一种即可）
   - 有开发板 + ST-Link：装 OpenOCD（`choco install openocd`）
   - 有开发板没烧录器：USB-TTL 串口模块 + stm32flash（BOOT0 跳高进串口烧录模式）
   - 没有开发板：QEMU 可以模拟 STM32 跑起来（后面课程给出命令）

## 构建第 1 课

```
cd bsp-course/stm32/01-minimal
make
```

产物：
- `build/blink.elf` — 带调试信息的 ELF（调试器用）
- `build/blink.bin` — 纯二进制，烧进 flash 0x08000000 的就是它

`make` 最后打印的 size 三列含义：
- `text` = flash 占用（代码 + 常量 + .data 初值）
- `data` = 上电时要从 flash 拷到 RAM 的已初始化变量
- `bss`  = 上电时清零的 RAM

附加命令：
- `make disasm` — 生成反汇编清单 build/blink.lst，可以看到 Reset_Handler 的真实机器码
- `make clean` — 清理（若报错，手动删 build 文件夹即可）

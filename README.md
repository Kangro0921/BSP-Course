# BSP 开发课程

从寄存器开始，亲手写一个完整的板级支持包（BSP）。
阶段一理解"机器"（STM32 裸机），阶段二理解"操作系统"（ARM Linux）。

> 📒 详细笔记在 `docs/`：`docs/day01-notes.md`（第 1-2 课）+ `docs/day02-notes.md`（第 3~7 课图解笔记，含全部思考题答案）+ `docs/pointer-notes.md`（裸机 C 指针写法全图解）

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

- [ ] **08-boot-flow** Linux 启动全景（[工程骨架已备](linux/08-boot-flow/README.md)，含知识卡片+脚本）
- [ ] **09-uboot** U-Boot 编译与命令行（[骨架已备](linux/09-uboot/README.md)）
- [ ] **10-device-tree** 设备树=board.h 终极形态（[骨架已备](linux/10-device-tree/README.md)，含手写 dts 练习）
- [ ] **11-kernel** 内核+字符/platform 驱动（[骨架已备](linux/11-kernel/README.md)，hello/dt-hello/dt-led 三源码）
- [ ] **12-buildroot** Buildroot 一键构建（[骨架已备](linux/12-buildroot/README.md)，含自有包模板）

## 深造路线

毕业后去哪？见 **`docs/roadmap.md`** —— 阶段二（Linux BSP）细化 + RTOS / 驱动 / 应用纵深三条分支 + 节奏与自检表。

## 环境档案（已全部就绪，2026-12-09/10 安装并实测）

| 组件 | 位置 | 状态 |
|---|---|---|
| arm-none-eabi-gcc 15.3.Rel1 | `D:\Coding\arm-gnu-toolchain\bin` | ✅ 在用户 PATH |
| GNU Make 4.4.1 | `D:\Coding\mingw64\bin\make.exe` | ✅ 在 PATH |
| OpenOCD 0.12.0 | `D:\Coding\openocd\bin` | ✅ 在用户 PATH |
| ST-Link/V2 驱动 | 自签 WinUSB 方案（见 day01-notes §2）| ✅ 设备 Status OK |
| gh CLI 2.106.1 | `D:\Coding\gh-cli\bin` | ✅ 备用 |

**硬件档案**见 `docs/00-prerequisites.md` 顶部（板卡/LED/按键/蜂鸣器/串口/烧录器全锁定）。

## 标准工作流（任何一课通用）

```bash
# 1. 编译（在对应课程目录）
make                                    # 产物 build/blink.elf + .bin，末尾打印 size
make disasm                             # 反汇编清单 build/blink.lst
make clean                              # 清理（报错就直接删 build 文件夹）

# 2. 烧录（用 ELF；烧 .bin 必须显式加 0x08000000 地址！）
D:/Coding/openocd/bin/openocd.exe \
  -s "D:/Coding/openocd/share/openocd/scripts" \
  -f interface/stlink.cfg -f target/stm32f1x.cfg \
  -c "program build/blink.elf verify reset exit"

# 3. 串口验证（04 课起）：板载 USB_232 口 → COMx → 115200-8-N-1 无流控
```

`make` 最后的 size 三列：`text`=flash 占用（代码+常量+.data 初值）、
`data`=上电要从 flash 拷到 RAM 的已初始化变量、`bss`=上电清零的 RAM。

## Git 分支约定

- `main` — 发布线（阶段一第 1-2 课验收版）
- `dev` — 实验线（第 3~7 课 + 全部文档，日常开发在这里）
- 合并发布：`git checkout main && git merge dev && git push`

# 09-uboot — U-Boot：亲手编译一个"能交互的 bootloader"

> 你在阶段一写过 rcc.c + uart.c——U-Boot 就是这俩的工业级豪华版。
> 本课从源码编译出 SPL + U-Boot，并在 QEMU 里见到它的命令行。

## 学习目标

1. 走通"源码 → defconfig → 编译 → 产物"全流程
2. 认识产物全家：`u-boot`（ELF）/ `u-boot.bin` / `u-boot-spl.bin`（真板还有 `.imx` 打包头）
3. 在 U-Boot 命令行里亲手玩：`printenv / md / fatload / bootm`
4. 读懂 U-Boot 里的"阶段一老朋友"：`udelay ≈ busy_delay`、`debug_uart ≈ uart_putc`

## 分步操作

```bash
# 1. 取源码（清华镜像，主仓库 u-boot/master）
./scripts/fetch-uboot.sh

# 2. 配置 + 编译（vexpress 是 QEMU 通用板，主线自带支持）
cd build/u-boot
make vexpress_ca9x4_defconfig
make -j$(nproc) CROSS_COMPILE=
#  ↑ QEMU 目标在 x86 上原生编译即可；真板时换 arm-linux-gnueabihf-

# 3. 在 QEMU 里启动它！
cd ../..
./scripts/run-uboot.sh
# 启动日志停住时"Hit any key to stop autoboot"——按回车进命令行

# 4. 命令行实验（对照阶段一知识）
# (u-boot) printenv            ← 环境变量（board.h 的远房亲戚）
# (u-boot) md 0x60000000       ← 内存读（你的"看寄存器"）
# (u-boot) mw 0x60000000 0x12345678  ← 内存写
# (u-boot) bdinfo              ← 板级信息（时钟/内存布局）
```

## 源码导读地图（带薪读代码）

| 你写过的 | U-Boot 里的位置 | 看什么 |
|---|---|---|
| startup.s | `arch/arm/cpu/armv7/start.S` | 同样有向量/跳 C 世界 |
| rcc.c | `board/freescale/imx6ull/...` 或 `arch/arm/mach-vexpress/` | 时钟/DDR 初始化 |
| uart_putc | `drivers/serial/pl01x.c` | putc/getc 一模一样的套路 |
| 72MHz 计算 | `cmd/` 目录 | 每条命令都是一个 C 函数 |
| .ld 链接脚本 | `arch/arm/cpu/u-boot.lds` | 段摆布思想相同 |

## 真板分支（i.MX6ULL）

产物 `u-boot-spl-ddr512.imx` 用 `dd` 写入 SD 卡裸偏移（`seek=1 conv=fsync`，i.MX6 系从 1KB 偏移起）——对照第 8 课 BootROM"读启动介质头部"的知识。

## 思考题

1. SPL 为什么不能直接加载 Linux 内核、非得先上 U-Boot？（提示：DDR 初始化时序 + 交互性 + 介质多样性）
2. `bootm` 与 `bootz` 的区别？（镜像格式：legacy uImage vs zImage+fdt）
3. 环境变量存在哪？为什么改了 `bootdelay` 不用重编译？

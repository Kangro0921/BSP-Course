# 知识卡片：启动链每一环的"为什么"

> 配合 08-boot-flow/README.md 使用。每一环按"职责 / 输入 / 输出 / 对应阶段一"四要素拆解。

## 1. BootROM（芯片出厂固化的代码）

```
 职责：① 读 BOOT 引脚电平，决定从哪个介质启动（SD/eMMC/NAND/SPI/UART）
      ② 把"下一环"的头部几 KB 拷到片上 SRAM 执行
 输入：电源稳定（复位释放）
 输出：跳到 SRAM 里的下一环（SPL）
 为什么只有几 KB：此时 DDR 还没初始化，只有片上 SRAM 可用
 对应阶段一：无（芯片送你的礼物）——但"读引脚决定行为"很像你的 BOOT0 跳线
```

## 2. SPL / X-Loader（Second Program Loader）

```
 职责：初始化 DDR（内存条还没醒，得先叫醒）→ 加载完整 U-Boot 到 DDR
 输入：BootROM 给的"被拷进 SRAM 的自己"
 输出：DDR 里躺着完整 U-Boot，PC 跳过去
 特点：它本身就是一个小裸机程序！有链接脚本、有 startup
 对应阶段一：startup.s 的 Reset_Handler + rcc.c 时钟初始化 —— 一模一样的活
 真板细节：SPL 被打包在 U-Boot 编译产物里（u-boot-spl.bin / .imx 头部）
```

## 3. U-Boot（通用引导程序）

```
 职责：① 硬件级初始化（串口/时钟/存储控制器）——"能交互的最小系统"
      ② 从启动介质加载内核镜像 + 设备树到内存
      ③ 传参（命令行 cmdline）+ 跳内核（bootm）
 交互：bootdelay 秒内按键可进命令行（md/mw/fatload/bootm/printenv…）
 对应阶段一：rcc.c + uart.c + flash 操作 + main 的"豪华全家桶"
 你会喜欢的点：U-Boot 的 printf/delay/gpio API 和你的 BSP 高度同构
```

## 4. Kernel（Linux 内核）

```
 职责：解压自身 → 初始化内存管理/调度器/驱动 → 解析设备树 → 挂根文件系统 → 启动 init
 输入：U-Boot 给的（镜像地址、dtb 地址、cmdline）
 输出：第一个用户态进程 init（PID 1）
 关键概念：设备树在此刻被解析——board.h 变成了"运行期配置"
 对应阶段一：整个 BSP 的内核级重写 + 多任务调度
```

## 5. RootFS + init

```
 职责：init 进程读 /etc/inittab → 拉起 shell / 服务
 组成：BusyBox（一个二进制顶 ls/cd/cat/mount… 一百个命令）
 对应阶段一：main.c 主循环（应用层的"总入口"哲学相同）
 QEMU 主线：initramfs（内存中的根文件系统）最简单；
            之后第 12 课用 Buildroot 构建 SD 卡 ext4 根分区
```

## 链路诊断心法（BSP 工程师的日常）

```
 串口没输出     → BootROM/SPL 阶段挂（检查启动介质/BOOT 引脚/供电）
 "Starting kernel..."后死 → 内核解压/设备树/earlycon 三大嫌疑
 "Run /sbin/init" 后死  → 根文件系统缺 init、console 参数错
 卡在 shell 前   → inittab/getty 配置
 方法论：先确认"死在哪一环"，再进对应环节的调试——
        和阶段一"Target voltage 0V = 先查供电"同一种思维
```

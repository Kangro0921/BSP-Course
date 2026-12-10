# 08-boot-flow — Linux 启动全景：BootROM → Shell

> **阶段二最重要的一课**。整条链路你将在 QEMU 里亲手跑通，
> 且每一环都对应你阶段一写过的东西——裸机经验全部变现。

## 学习目标

1. 能画出从"上电"到"shell 提示符"的完整链路图（产物+职责）
2. 能说出每一环"对应阶段一的哪个文件"
3. 在 QEMU 里启动一个最小 Linux，观察每环的日志证据

## 启动链全景（背下来）

```
┌──────────┐   ┌──────────┐   ┌─────────────┐   ┌────────┐   ┌───────────┐
│ BootROM  │──▶│ SPL/X-Loader│──│   U-Boot    │──▶│ Kernel │──▶ RootFS/init│
│(芯片固化) │   │(初始化DDR  │   │(uboot命令行  │   │        │   │(shell出现) │
│ 读启动引脚 │   │ 加载U-Boot)│   │ 加载内核+dtb)│   │        │   │           │
└──────────┘   └──────────┘   └─────────────┘   └────────┘   └───────────┘
   ↓对应↓           ↓对应↓          ↓对应↓           ↓对应↓         ↓对应↓
 阶段一:           阶段一:          阶段一:          阶段一:        阶段一:
 (芯片的"复位默认") startup.s       rcc.c+uart.c    整个BSP       main.c
                   的Reset_Handler  的"豪华版"      +调度器        主循环
```

## 分步操作（QEMU vexpress 路线）

> 🪟 **纯 Windows 用户（WSL 被管控拦截的机器）走这条**：
> 完整手册见 `docs/phase2-env-windows.md`，三步脚本：
> ```bash
> ./scripts/setup-qemu-win.sh        # ① 装 QEMU+dtc（MSYS2，免管理员）
> ./scripts/fetch-prebuilt-win.sh    # ② 取现成内核/dtb + Alpine initramfs（免编译）
> ./scripts/run-win.sh              # ③ 启动！（Git Bash 直接跑）
> ```

```bash
# 前置：linux/README.md 的环境安装完成（WSL2 路线）
# 1. 取最小套件（内核+dtb+根文件系统：BusyBox 制作的 initramfs）
./scripts/fetch-minimal.sh        # 下载/构建四件套

# 2. 启动！观察三段日志：U-Boot? ——QEMU 直接 -kernel 跳过了 BootROM/SPL/U-Boot
./scripts/run.sh                  # 内核解压→驱动注册→VFS→init→shell

# 3. 日志考古（对照知识点）
dmesg | head -30                  # 内核启动时间轴
ls /proc/device-tree/             # 设备树在运行期的真身！（第 10 课伏笔）
```

## 日志读图指南（启动时逐行对应）

```
Booting Linux on physical CPU 0    ← 内核接管，从此 CPU 归调度器管
Memory: xxxK/xxxK available        ← 内存管理单元（mm）上线
clocksource: ...                   ← 时钟子系统（你的 rcc.c 亲戚）
serial: ... 115200...n8            ← tty 驱动注册（你的 uart.c 亲戚）
VFS: Mounted root (initramfs)     ← 根文件系统挂载
Starting init: /sbin/init...       ← 第一个用户态进程！（main 的等价物）
Welcome to Buildroot /BusyBox      ← shell 就绪，链路打通 ✅
```

## 思考题（下次课讲）

1. QEMU 的 `-kernel` 跳过了 BootROM/SPL/U-Boot——真机上这三个"跳不过"的环节各解决什么 QEMU 免掉的问题？
2. 内核镜像为什么常是 zImage（压缩的）？谁负责解压、解压到哪里？
3. `console=ttyAMA0` 这个启动参数一路上被谁读取、谁消费？

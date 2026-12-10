# 阶段二：ARM Linux BSP（QEMU 主线 + 真板分支）

> 阶段一你从寄存器长出了裸机 BSP；阶段二把同一套思想放进操作系统——
> 从 BootROM 到 RootFS 的整条启动链，每一环都亲手过一遍。

## 路线总览

| 课 | 主题 | QEMU 虚拟路线（零成本主线） | 真板路线（i.MX6ULL） |
|---|---|---|---|
| 08 | 启动全景 BootROM→SPL→U-Boot→Kernel→RootFS | `vexpress` 板 | 同 |
| 09 | U-Boot 编译与命令 | QEMU 直接加载 ELF | SD 卡烧写 |
| 10 | 设备树（board.h 的终极形态） | dtc 反编译对照 | 修改 .dts 点灯 |
| 11 | 内核启动 + 第一个字符驱动 | -kernel 启动 + insmod | NFS 根文件系统 |
| 12 | Buildroot 一键构建整套系统 | qemu_x86/versatile 配方 | 自定义板级 defconfig |

## 环境安装（跑第 8 课前完成）

> 🪟 **WSL 被安全软件拦截（"403 已禁止"）的机器 → 纯 Windows 路线**：
> 见 `docs/phase2-env-windows.md` 完整手册（QEMU Windows 版 + 免编译产物 + Git Bash 三步脚本）。
> 第 8/10 课全程可跑；第 9/12 课的"编译大件"环节届时再解决编译环境（三个选择见手册第三部分）。

对 Claude 说"装阶段二环境"即可代装（WSL2 路线）：

1. **WSL2 + Ubuntu 22.04**（Linux BSP 的主场）
   ```powershell
   wsl --install -d Ubuntu-22.04
   ```
2. **基础工具**（WSL 内）
   ```bash
   sudo apt install -y build-essential bc bison flex libssl-dev \
        libncurses-dev device-tree-compiler qemu-system-arm \
        git cpio python3 python3-pip
   ```
3. **验证**：`qemu-system-arm --version`、`dtc --version`

## 目录约定

```
linux/
├── README.md            本文件：总览 + 环境安装
├── 08-boot-flow/        每课子目录：
│   ├── README.md         学习目标 + 分步操作 + 思考题
│   ├── docs/             本课知识卡片（启动链详解等）
│   └── scripts/          可执行脚本（fetch/build/run 一键化）
├── 09-uboot/
│   ├── patches/          移植时的补丁存放处
│   └── scripts/
├── 10-device-tree/
│   ├── dts/              我们自己写的设备树源文件
│   └── scripts/
├── 11-kernel/
│   ├── drivers/          课堂练习驱动源码（hello/led/i2c…）
│   └── scripts/
└── 12-buildroot/
    ├── configs/          自定义 defconfig
    └── scripts/
```

## 与阶段一的概念映射（先背下来，处处用得上）

| 阶段一（裸机） | 阶段二（Linux） |
|---|---|
| startup_stm32f103.s | BootROM（固化）+ SPL |
| stm32f103.ld | U-Boot 的重定位链接脚本 |
| rcc.c 时钟初始化 | U-Boot board_init / SPL |
| board.h 板级参数 | **设备树 .dts**（运行期描述！）|
| gpio.c/led.c 驱动 | 内核 gpio/leds 子系统驱动 |
| uart_putc 轮询 | 8250 串口驱动 + tty 子系统 |
| SysTick 1ms 节拍 | 内核调度时钟 + timer 子系统 |
| main.c 主循环 | init 进程 → shell → 你的程序 |
| make + 烧录 | Kbuild + Buildroot + 启动介质 |

## 网络受限环境注意

- Linux 内核 / U-Boot 源码优先用国内镜像：
  - 清华 TUNA：`https://mirrors.tuna.tsinghua.edu.cn/kernel.org/`
  - U-Boot：`https://mirrors.tuna.tsinghua.edu.cn/u-boot/`（或 gitee 镜像）
  - Buildroot：`https://mirrors.tuna.tsinghua.edu.cn/buildroot/`（或 gitee）
- apt 换清华源（WSL 内一次性操作）
- GitHub 抽风规律同阶段一：失败就重试，本地提交永远安全

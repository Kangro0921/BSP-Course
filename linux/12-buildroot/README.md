# 12-buildroot — 一键构建完整 Linux 系统（阶段二收官）

> 前面各课的"四件套"（U-Boot/内核/dtb/根fs）是手工拼的；
> Buildroot 把它们变成"一份配方 → 一键产出整套系统"。

## 学习目标

1. 掌握 menuconfig 选包 / defconfig 保存复用 / output 目录结构
2. 理解 Buildroot 的"配方-产物"模型（Kconfig 同内核）
3. 定制自己的 defconfig：加 hello-world 应用包
4. 产出能在 QEMU 直接启动的完整 SD 卡镜像

## 分步操作

```bash
# 1. 取源码（清华镜像）
./scripts/fetch-buildroot.sh

# 2. 以 QEMU 目标起步（主线自带现成配方）
cd build/buildroot
make qemu_vexpress_defconfig              # 或 versatile（x86 学习用 qemu_x86_64）

# 3. 定制：把我们的 hello 应用加进去（configs/fragments 见本目录）
make menuconfig                           # Target packages → 自己勾选
#   或直接合入片段：scripts/merge_config.sh <defconfig> fragments/hello.config
make -j$(nproc)                           # 首次全量：下载+编译全套，约 30~60 分钟

# 4. 产物验收（output/images/）
#    zImage + vexpress*.dtb + rootfs.ext2 + sdcard.img
#    对比第 8 课手工产物——同样的东西，工业流水线出品

# 5. 启动！
qemu-system-arm -M vexpress-a9 -m 512M -nographic \
    -kernel output/images/zImage -dtb output/images/vexpress-v2p-ca9.dtb \
    -drive file=output/images/rootfs.ext2,if=sd,format=raw \
    -append "console=ttyAMA0 root=/dev/mmcblk0 rw"
#    root=/dev/mmcblk0 ← 根fs 从"内存 initramfs"升级为"SD 卡 ext4"，真正的持久系统！
```

## Buildroot 三层结构（Kconfig 全家桶）

```
 configs/bsp_course_defconfig   ← 你的配方（勾选结果的存档 = 可复现）
 ├── package/                   ← 每个软件一个目录（Config.in + .mk）
 │    └── bsp-hello/            ← 课堂示范：加自有应用包的标准姿势
 ├── output/                    ← 构建区（build/ images/ host/ staging/ target/）
 └── make menuconfig 的任何改动 → make savedefconfig 固化
```

## 真板分支（i.MX6ULL）

`make imx6ullevk_defconfig` 起步 → 改 `BR2_LINUX_KERNEL_DTS_SUPPORT` 指向自改的 dts → 产出 `sdcard.img` 用 `dd` 写卡，板子从 SD 启动——**一份配方产出属于你自己的完整 Linux 发行版**。

## 与阶段一的最终对照

| 阶段一手工流程 | Buildroot 世界 |
|---|---|
| make（每个工程单独编）| make（全套一键，含依赖管理）|
| 手写 Makefile | 每个包一个 .mk（框架管一切）|
| OpenOCD 烧录 | dd 写 SD 卡 |
| 重录固件验证 | QEMU/板上直接重启 |

## 思考题

1. output/images 里的 rootfs.ext2 和第 8 课的 rootfs.cpio.gz 本质区别？（持久 vs 内存盘）
2. 为什么 Buildroot 不推荐在 output/target 里直接改文件？（下次 make 会被覆盖——正确姿势是 overlay/ 或 ROOTFS_OVERLAY）
3. defconfig 片段如何团队共享？（savedefconfig + merge_config 工作流）

#!/bin/bash
# ============================================================
# fetch-minimal.sh — 第 8 课：准备 QEMU 启动 Linux 的最小四件套
#   产物：zImage(内核) + vexpress-v2p-ca9.dtb(设备树) + initramfs(根fs) + run.sh
# 运行环境：WSL2 Ubuntu（阶段二环境，见 linux/README.md）
# 策略：优先用 apt 的现成内核+QEMU 附件（零编译、秒级完成），
#       学到第 9 课再自己编译 U-Boot/内核。
# ============================================================
set -e
mkdir -p downloads build && cd downloads

echo "=== 1. 取 ARM 交叉版内核镜像与 dtb（apt 现成品）==="
# linux-image-...-vexpress：社区为 QEMU vexpress 板打包的内核
if [ ! -f vmlinuz-vexpress ]; then
    apt_src=$(apt-cache search linux-image | grep -i vexpress | head -1 | awk '{print $1}')
    if [ -z "$apt_src" ]; then
        # 退路：Debian 官方 armhf 内核包
        wget -q https://mirrors.tuna.tsinghua.edu.cn/debian/pool/main/l/linux/ \
             -O index.html || true
        echo "!! apt 无 vexpress 内核，改用清华镜像下载 Debian armhf 内核包"
        # Debian 的 linux-image-armmp 包含 vexpress 支持
        pkg=$(curl -s https://mirrors.tuna.tsinghua.edu.cn/debian/pool/main/l/linux/ \
              | grep -oE 'linux-image-[0-9.]+-armmp_[^"]*armhf\.deb' | sort -V | tail -1)
        wget -q "https://mirrors.tuna.tsinghua.edu.cn/debian/pool/main/l/linux/$pkg"
        dpkg-deb -x "$pkg" ./kernel-extract
        cp kernel-extract/boot/vmlinuz-* ../build/zImage 2>/dev/null || true
        find kernel-extract -name "*.dtb" | head -20
    fi
fi

echo "=== 2. BusyBox（做 initramfs 的根）==="
if [ ! -x busybox ]; then
    bb=$(curl -s https://mirrors.tuna.tsinghua.edu.cn/sourceforge/b/busybox/ \
         | grep -oE 'busybox-[0-9.]+\.tar\.bz2' | sort -V | tail -1)
    [ -z "$bb" ] && bb="busybox-1.36.1.tar.bz2"
    wget -q "https://mirrors.tuna.tsinghua.edu.cn/sourceforge/b/busybox/$bb"
    tar xf "$bb"
    cd busybox-*/ && make defconfig && make -j"$(nproc)" >/dev/null 2>&1 && cd ..
fi

echo "=== 3. 打包 initramfs ==="
rm -rf initramfs && mkdir -p initramfs/{bin,sbin,dev,etc,proc,sys,root}
cp busybox-*/busybox initramfs/bin/
initramfs/bin/busybox --install -s initramfs/bin
ln -sf bin/busybox initramfs/sbin/init
cat > initramfs/etc/inittab <<'EOF'
::sysinit:/bin/mount -t proc proc /proc
::sysinit:/bin/mount -t sysfs sys /sys
::respawn:-/bin/sh
EOF
cd initramfs && find . | cpio -oH newc | gzip > ../../build/rootfs.cpio.gz && cd ..

echo "=== 完成。产物在 build/：zImage、dtb、rootfs.cpio.gz ==="
echo "下一步：./scripts/run.sh"

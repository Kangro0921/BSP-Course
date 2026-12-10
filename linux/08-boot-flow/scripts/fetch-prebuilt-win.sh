#!/bin/bash
# ============================================================
# fetch-prebuilt-win.sh — 腿 1 核心：免编译获取"能跑的"三件套
#   zImage + vexpress dtb + initramfs（Alpine minirootfs 改造）
# 运行环境：Git Bash（Windows），配合 setup-qemu-win.sh 之后的 QEMU
# 产物：build/zImage  build/vexpress-v2p-ca9.dtb  build/rootfs.cpio.gz
#
# 为什么免编译可行（教学要点）：
#   第 8 课的目标是"看懂启动链"，产物怎么来不影响链路认知；
#   Debian/Alpine 官方产物质量比自编的更稳（至少不踩编译坑）。
# ============================================================
set -e
cd "$(dirname "$0")"
mkdir -p build downloads && cd downloads

TUNA="https://mirrors.tuna.tsinghua.edu.cn"

echo "=== 1. Alpine minirootfs（armhf）→ 未来转成 initramfs ==="
ALPINE_VER=$(curl -s "$TUNA/alpine/latest-stable/releases/armhf/" \
             | grep -oE 'alpine-minirootfs-[0-9.]+-armhf\.tar\.gz' | sort -V | tail -1)
if [ -n "$ALPINE_VER" ] && [ ! -f "$ALPINE_VER" ]; then
    curl -fsL "$TUNA/alpine/latest-stable/releases/armhf/$ALPINE_VER" -o "$ALPINE_VER"
fi
echo "OK: ${ALPINE_VER:-(已有)}"

echo "=== 2. 打包 initramfs（Alpine rootfs + init 脚本）==="
cd ../build
rm -rf rootfs-src && mkdir rootfs-src
tar xzf "../downloads/$ALPINE_VER" -C rootfs-src
# 挂 proc/sys + 直接给 shell（对照 boot-chain.md 第 5 环）
cat > rootfs-src/init <<'EOF'
#!/bin/sh
mount -t proc proc /proc
mount -t sysfs sys /sys
echo
echo "===== BSP Course Lesson 8: initramfs (Alpine) ====="
echo "     链路已通：BootROM→(QEMU 代替)→Kernel→init→现在，shell 归你"
echo "     试试：ls /proc/device-tree/  ← 设备树在运行期的真身"
echo "=========================================="
exec sh
EOF
chmod +x rootfs-src/init
cd rootfs-src && find . | cpio -oH newc 2>/dev/null | gzip > ../rootfs.cpio.gz && cd ..

echo "=== 3. 内核 + dtb：Debian armhf 官方内核包 ==="
# linux-image-armmp 包含 vexpress 支持；用清华 Debian 镜像
KERNEL_DIR=$(curl -s "$TUNA/debian/pool/main/l/linux/" | true)
# Debian 的内核包名随版本变化，这里搜索 armmp 最新版
KPKG=$(curl -s "$TUNA/debian/pool/main/l/linux/" \
       | grep -oE 'linux-image-[0-9]+\.[0-9]+\.[0-9]+-[0-9]+-armmp_[^"]*_armhf\.deb' \
       | sort -V | tail -1)
if [ -n "$KPKG" ]; then
    [ -f "../downloads/$KPKG" ] || curl -fsL "$TUNA/debian/pool/main/l/linux/$KPKG" \
                                      -o "../downloads/$KPKG"
    dpkg_deb="../downloads/$KPKG"
    # Git Bash 下解 deb：ar 是 binutils 的，arm 工具链里有！
    AR="/d/Coding/arm-gnu-toolchain/bin/arm-none-eabi-ar"
    "$AR" x "$dpkg_deb" --output=kernel-extract 2>/dev/null || {
        mkdir -p kernel-extract && (cd kernel-extract && "$AR" x "$dpkg_deb"); }
    tar xf kernel-extract/data.tar.xz -C kernel-extract 2>/dev/null || tar xf kernel-extract/data.tar.* -C kernel-extract
    # Debian 的 vmlinuz 已是 zImage 格式，直接可用；dtb 也在包里
    cp kernel-extract/boot/vmlinuz-* zImage 2>/dev/null || \
        find kernel-extract -name "vmlinuz*" -exec cp {} zImage \;
    find kernel-extract/usr/lib/linux-image-*/dtbs -name "vexpress-v2p-ca9.dtb" \
        -exec cp {} vexpress-v2p-ca9.dtb \; 2>/dev/null || true
    echo "OK: 内核 + dtb"
else
    echo "!! 清华 Debian 镜像上没找到 armmp 内核包（版本变动）"
    echo "   退路：在 https://mirrors.tuna.tsinghua.edu.cn/debian/pool/main/l/linux/"
    echo "        手动找 linux-image-*-armmp_*_armhf.deb 放进 downloads/ 后重跑"
fi

echo "=== 完成。build/ 里应有：zImage / vexpress-v2p-ca9.dtb / rootfs.cpio.gz ==="
ls -la ../build/ | grep -E "zImage|dtb|cpio" || echo "（检查上方输出）"
echo "下一步：./scripts/run-win.sh"

#!/bin/bash
# ============================================================
# run.sh — 第 8 课：QEMU 启动 vexpress + 最小 Linux
# 观察点：内核启动日志逐行 = boot-chain.md 的"内核"环节实证
# 退出 QEMU：先按 Ctrl-A 再按 X
# ============================================================
set -e
cd "$(dirname "$0")/../../08-boot-flow/build"

echo "启动 QEMU（vexpress-a9，串口即当前终端）..."
echo "退出方法：先按 Ctrl-A，松开再按 X"
echo "=========================================="

qemu-system-arm \
    -M vexpress-a9 \
    -cpu cortex-a9 \
    -m 512M \
    -kernel zImage \
    -dtb vexpress-v2p-ca9.dtb \
    -initrd rootfs.cpio.gz \
    -append "console=ttyAMA0 rdinit=/sbin/init" \
    -nographic

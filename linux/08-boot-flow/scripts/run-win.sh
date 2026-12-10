#!/bin/bash
# ============================================================
# run-win.sh — 纯 Windows：QEMU 启动 vexpress + 最小 Linux
# 前置：setup-qemu-win.sh + fetch-prebuilt-win.sh 都已跑过
# 退出 QEMU：先按 Ctrl-A 松开再按 X
# ============================================================
set -e
cd "$(dirname "$0")/../build"

QEMU="/d/Coding/qemu-win/mingw64/bin/qemu-system-arm.exe"
[ -x "$QEMU" ] || { echo "!! QEMU 未安装——先跑 setup-qemu-win.sh"; exit 1; }
[ -f zImage ]  || { echo "!! 缺 zImage——先跑 fetch-prebuilt-win.sh"; exit 1; }

echo "启动 QEMU（vexpress-a9）。退出：Ctrl-A 然后 X"
echo "======================================================"

"$QEMU" \
    -M vexpress-a9 \
    -cpu cortex-a9 \
    -m 512M \
    -kernel zImage \
    -dtb vexpress-v2p-ca9.dtb \
    -initrd rootfs.cpio.gz \
    -append "console=ttyAMA0" \
    -nographic \
    -no-reboot

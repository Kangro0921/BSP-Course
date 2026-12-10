#!/bin/bash
# ============================================================
# run-uboot.sh — 第 9 课：QEMU 跑起自己编译的 U-Boot
# 前置：build/u-boot 里已完成 vexpress_ca9x4_defconfig + make
# 退出：Ctrl-A 然后 X
# ============================================================
set -e
cd "$(dirname "$0")/../build/u-boot"

qemu-system-arm \
    -M vexpress-a9 \
    -cpu cortex-a9 \
    -m 512M \
    -nographic \
    -kernel u-boot
# -kernel 直接加载 ELF（QEMU 替你干了 BootROM+SPL 的活——
#  真板这两个环节一个都免不了，这正是第 8 课思考题 1 的答案）

#!/bin/bash
# ============================================================
# fetch-uboot.sh — 第 9 课：获取 U-Boot 源码（清华镜像优先）
# 运行环境：WSL2 Ubuntu。产物：build/u-boot/
# ============================================================
set -e
mkdir -p build && cd build

if [ -d u-boot ]; then
    echo "u-boot 已存在，跳过下载"
    exit 0
fi

echo "=== 方案 A：清华 TUNA 镜像（主线 tar 包）==="
if wget -q --spider "https://mirrors.tuna.tsinghua.edu.cn/u-boot/" 2>/dev/null; then
    # 拉取最新 v2024.x tar 包
    ver=$(curl -s https://mirrors.tuna.tsinghua.edu.cn/u-boot/ \
          | grep -oE 'u-boot-[0-9]+\.[0-9]+(-rc[0-9]+)?\.tar\.bz2' \
          | sort -V | tail -1)
    if [ -n "$ver" ]; then
        wget -q "https://mirrors.tuna.tsinghua.edu.cn/u-boot/$ver"
        tar xf "$ver" && mv "u-boot-${ver%.tar.bz2}" u-boot
        echo "OK: $ver"
        exit 0
    fi
fi

echo "=== 方案 B：git（gitee 镜像，GitHub 抽风时的退路）==="
git clone --depth 1 https://gitee.com/mirrors/u-boot.git u-boot
echo "OK: gitee 镜像"

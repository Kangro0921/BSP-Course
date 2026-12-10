#!/bin/bash
# ============================================================
# fetch-buildroot.sh — 第 12 课：获取 Buildroot 源码（清华镜像优先）
# 运行环境：WSL2 Ubuntu
# ============================================================
set -e
mkdir -p build && cd build

if [ -d buildroot ]; then
    echo "buildroot 已存在，跳过"
    exit 0
fi

echo "=== 方案 A：清华 TUNA 镜像 ==="
ver=$(curl -s https://mirrors.tuna.tsinghua.edu.cn/buildroot/ \
      | grep -oE 'buildroot-[0-9]{4}\.[0-9]{2}(\.[0-9])?\.tar\.gz' \
      | sort -V | tail -1)
if [ -n "$ver" ]; then
    wget -q "https://mirrors.tuna.tsinghua.edu.cn/buildroot/$ver"
    tar xf "$ver" && mv "buildroot-${ver%.tar.gz}" buildroot
    echo "OK: $ver"
    exit 0
fi

echo "=== 方案 B：gitee 镜像 ==="
git clone --depth 1 https://gitee.com/mirrors/buildroot.git buildroot
echo "OK: gitee"

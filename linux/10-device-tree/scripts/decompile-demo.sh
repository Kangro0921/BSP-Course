#!/bin/bash
# ============================================================
# decompile-demo.sh — 第 10 课：反编译官方 dtb，肉眼读"标准写法"
# 用第 8 课的 vexpress dtb 做教材
# ============================================================
set -e
cd "$(dirname "$0")/../.."

DTB=$(find build -name "vexpress*.dtb" 2>/dev/null | head -1)
if [ -z "$DTB" ]; then
    echo "!! 没找到 vexpress dtb——请先跑 08-boot-flow/scripts/fetch-minimal.sh"
    exit 1
fi

echo "=== 反编译 $DTB ==="
dtc -I dtb -O dts -o build/demo-decompiled.dts "$DTB"
echo "产物：build/demo-decompiled.dts"
echo
echo "=== 导览：重点看这几段 ==="
grep -n -A3 "chosen\|memory@\|uart@\|gpio@\|watchdog" build/demo-decompiled.dts | head -40
echo
echo "作业：对照 docs 里的语法卡片，把 chosen(uart 传参) 和 memory@ 的每行读懂"

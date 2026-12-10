#!/bin/bash
# ============================================================
# setup-qemu-win.sh — 纯 Windows 安装 QEMU + dtc（阶段二腿 1）
# 运行环境：Git Bash（不需要管理员权限！）
# 安装位置：D:\Coding\qemu-win\mingw64\bin
# 方法：MSYS2 官方包 + 依赖闭包递归补齐（同 OpenOCD 安装法）
# ============================================================
set -e
REPO="https://repo.msys2.org/mingw/mingw64"
DEST="/d/Coding/qemu-win"
PY="/c/Users/czpct_kallipb/AppData/Local/Programs/Python/Python312/python.exe"

mkdir -p "$DEST"
LIST=$(curl -s "$REPO/")

fetch() {   # fetch <包名模式> —— 下载并解压一个 MSYS2 包
    local f
    f=$(echo "$LIST" | grep -oE "mingw-w64-x86_64-$1-[0-9][^-]*-[0-9]+-any\.pkg\.tar\.zst" | tail -1)
    if [ -z "$f" ]; then echo "!! 未找到包: $1"; return 1; fi
    curl -fsL "$REPO/$f" -o "/tmp/pkg.tar.zst"
    /c/Windows/System32/tar.exe -xf "$(cygpath -w /tmp/pkg.tar.zst)" -C "$(cygpath -w $DEST)"
    echo "OK: $f"
}

echo "=== 1. 安装 qemu-system-arm 与 dtc 本体 ==="
fetch "qemu-system-arm"
fetch "qemu-system-data"
fetch "dtc"
fetch "dtc-git" 2>/dev/null || true

echo "=== 2. 递归补齐 DLL 依赖闭包 ==="
# 方法与 2026-12-09 装 OpenOCD 相同：pefile 解析 import 表，
# 缺什么就从 MSYS2 拉什么，循环直到无缺口
"$PY" - <<'PYEOF'
import os, re, pefile
dest = r'D:\Coding\qemu-win\mingw64\bin'
missing_prev = None
for round in range(10):
    local = {f.lower() for f in os.listdir(dest)}
    missing = set()
    for f in os.listdir(dest):
        if not f.lower().endswith(('.exe', '.dll')):
            continue
        try:
            pe = pefile.PE(os.path.join(dest, f))
            for e in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
                d = e.dll.decode().lower()
                if d not in local and not d.startswith('api-ms-win') \
                   and d not in ('kernel32.dll','user32.dll','msvcrt.dll','ws2_32.dll',
                                 'advapi32.dll','setupapi.dll','shell32.dll','ole32.dll',
                                 'oleaut32.dll','cfgmgr32.dll','wintrust.dll','crypt32.dll',
                                 'gdi32.dll','imm32.dll','winmm.dll','comctl32.dll',
                                 'comdlg32.dll','shlwapi.dll','dnsapi.dll','iphlpapi.dll',
                                 'version.dll','uxtheme.dll','dwmapi.dll','opengl32.dll',
                                 'wsock32.dll','netapi32.dll','userenv.dll','powrprof.dll',
                                 'secur32.dll','bcrypt.dll','ncrypt.dll','ntdll.dll'):
                    missing.add(d)
        except Exception:
            pass
    if not missing or missing == missing_prev:
        print('缺:', missing if missing else '无 —— 闭包完整 ✓')
        break
    print(f'第 {round+1} 轮缺: {missing}')
    with open(os.path.join(os.environ.get('TMP','/tmp'), 'qemu-missing.txt'), 'w') as fp:
        fp.write('\n'.join(sorted(missing)))
    missing_prev = missing
PYEOF

# 由 Python 报出的缺失清单，从 MSYS2 拉对应包
# MSYS2 的 DLL 命名规律：libXXX-N.dll 属于包 "XXX"（如 libpixman-1-0.dll → pixman）
if [ -f "$TMP/qemu-missing.txt" ] && [ -s "$TMP/qemu-missing.txt" ]; then
    for dll in $(cat "$TMP/qemu-missing.txt"); do
        base=$(echo "$dll" | sed -E 's/^lib([a-z0-9]+(-[a-z0-9]+)?)-[0-9]+\.dll$/\1/i; s/\.dll$//')
        echo "--- 补依赖: $dll → 尝试包 $base"
        fetch "$base" || true
        fetch "${base}0" || true
    done
fi

echo "=== 3. 清理解包残留 ==="
rm -f "$DEST/.PKGINFO" "$DEST/.MTREE" "$DEST/.BUILDINFO" 2>/dev/null
rmdir "$DEST"/*.pkg.tar.zst 2>/dev/null || true

echo "=== 4. 验证 ==="
"$DEST/mingw64/bin/qemu-system-arm.exe" --version | head -1
"$DEST/mingw64/bin/dtc.exe" --version | head -1
echo "完成。PATH 建议（手动加一次）：D:\\Coding\\qemu-win\\mingw64\\bin"

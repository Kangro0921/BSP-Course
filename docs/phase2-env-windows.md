# 阶段二环境准备（纯 Windows 路线 · 完整操作手册）

> 适用场景：本机为受管控电脑（WSL 安装被安全软件拦截"403 已禁止"），
> 或者不想开系统功能的任何用户。
> 原则：**全部工具都是普通用户态程序**——MSYS2 包 + 官方预编译产物，
> 不碰系统功能、不需要虚拟机、不需要管理员权限。

## 总览：两条腿走路

```
 腿 1：运行环境（今天就能跑）—— 纯 Windows
   QEMU(Windows 版) + dtc + 现成内核/dtb + 自制 initramfs

 腿 2：编译环境（第 9/12 课需要）—— 三个选择按优先级：
   ① 公司开放 WSL / 虚拟机 → 正统路线（问 IT 一句话的事）
   ② 纯 Windows + MSYS2 交叉工具链 → 可行但坑多（本文档附录 B）
   ③ 外部 Linux 服务器 / 云主机 → 有条件时最舒服
   （腿 1 不依赖腿 2：第 8、10 课全程用现成产物，无需编译大件）
```

---

## 第一部分：安装运行环境（约 15 分钟）

### 1. 安装 QEMU Windows 版（MSYS2 官方源，无需管理员）

在 Git Bash 里执行（与 OpenOCD 同一套方法）：

```bash
# 从 MSYS2 仓库下载 qemu-system-arm 相关包
REPO="https://repo.msys2.org/mingw/mingw64"
LIST=$(curl -s "$REPO/")
mkdir -p /d/Coding/qemu-win

for p in qemu-system-arm qemu-system-data; do
  f=$(echo "$LIST" | grep -oE "mingw-w64-x86_64-${p}-[0-9][^-]*-[0-9]+-any\.pkg\.tar\.zst" | tail -1)
  [ -n "$f" ] && curl -fsL "$REPO/$f" -o /tmp/$f \
    && /c/Windows/System32/tar.exe -xf "$(cygpath -w /tmp/$f)" -C "$(cygpath -w /d/Coding/qemu-win)" \
    && echo "OK: $f"
done

# QEMU 的依赖 DLL（glib/gtk 等一串）用依赖闭包脚本补齐：
#   见 scripts/setup-qemu-win.sh（自动递归补全，方法同装 OpenOCD 时）
/d/Coding/bsp-course/linux/08-boot-flow/scripts/setup-qemu-win.sh

# 验证
/d/Coding/qemu-win/mingw64/bin/qemu-system-arm.exe --version
```

> 注：QEMU Windows 包依赖较多（20+ DLL），脚本用 Python+pefile 递归解析补齐——
> 方法和 2026-12-09 装 OpenOCD 完全相同（见 day01-notes §1.4）。

### 2. 安装 dtc 设备树编译器

```bash
REPO="https://repo.msys2.org/mingw/mingw64"
f=$(curl -s "$REPO/" | grep -oE 'mingw-w64-x86_64-dtc-[0-9][^-]*-[0-9]+-any\.pkg\.tar\.zst' | tail -1)
curl -fsL "$REPO/$f" -o /tmp/dtc.pkg.tar.zst
/c/Windows/System32/tar.exe -xf "$(cygpath -w /tmp/dtc.pkg.tar.zst)" -C "$(cygpath -w /d/Coding/qemu-win)"
/d/Coding/qemu-win/mingw64/bin/dtc.exe --version
```

### 3. 取现成内核与设备树（腿 1 的核心思想：大件不编译）

```bash
# 内核 + dtb 来源：Debian armhf 官方包（清华镜像）
# vexpress 板在主线内核里一直受支持（CONFIG_ARCH_VEXPRESS）
cd /d/Coding/bsp-course/linux/08-boot-flow
./scripts/fetch-prebuilt-win.sh     # 详见脚本内注释
# 产物进 build/：zImage + vexpress-v2p-ca9.dtb
```

### 4. 制作 initramfs（用现成 BusyBox Windows 版？不行——见说明）

BusyBox 无官方 Windows 构建。**initramfs 的两个免编译来源**：

- **方案 i（推荐）**：Buildroot 官方 nightly 产物里的 rootfs（Aarch64/arm 的 tar 直接转 cpio）
- **方案 ii**：Alpine Linux minirootfs（armhf 版，下载即用）：
  ```
  https://mirrors.tuna.tsinghua.edu.cn/alpine/latest-stable/releases/armhf/
    → alpine-minirootfs-3.xx.x-armhf.tar.gz
  # 解包 → cpio 重打包 → initramfs 完成（脚本自动做）
  ```

fetch-prebuilt-win.sh 已内置方案 ii。

### 5. 启动！

```bash
./scripts/run-win.sh
# 串口即当前终端，看到内核日志滚动 → / # 提示符 → 成功
# 退出 QEMU：Ctrl-A 然后 X
```

---

## 第二部分：验收清单（打勾确认）

- [ ] `qemu-system-arm --version` 有输出
- [ ] `dtc --version` 有输出
- [ ] fetch-prebuilt-win.sh 跑完，build/ 里有 zImage/dtb/rootfs.cpio.gz
- [ ] run-win.sh 启动后能看到 `Booting Linux on physical CPU`
- [ ] 能进入 `/ #` 提示符并执行 `ls /proc/device-tree`（第 10 课伏笔）

---

## 第三部分：腿 2（编译环境）的三个选择

### 选择 ①：申请 WSL / 虚拟机（强烈建议优先问）

跟 IT 说这句话即可：
> "开发需要 Linux 构建环境，申请开放 WSL2（wsl --install）或提供一台 Linux 虚拟机"
> 这是标准开发需求，管控策略一般有白名单流程。

开放后直接按 `linux/README.md` 的环境安装章节走。

### 选择 ②：纯 Windows 编译（MSYS2 路线，可行但有坑）

附录 B 给出完整步骤与已知坑。适用：只做第 9 课 U-Boot 编译体验。

### 选择 ③：远程 Linux

公司有跳板/开发机/云主机 → `ssh` 上去按 `linux/README.md` 装，本地只跑 QEMU（产物 scp 回来）。家用服务器也行（记忆里有你的家用服务器档案）。

---

## 附录 A：为什么纯 Windows 编译大件很痛苦（知其所以然）

- 内核/U-Boot/BusyBox 的 Makefile 重度依赖 POSIX shell 语义（`$$var`、进程替换、`test` 行为差异）
- MSYS2 的 bash 能跑，但路径翻译（C:\ ↔ /c/）+ 大小写不敏感文件系统会随机踩雷
- 工具链版本敏感：内核各版本对 gcc 版本有上下限
- 结论：**能跑（第 8/10 课），能编（折腾），长期开发不推荐**

## 附录 B：MSYS2 编译路线速查（进阶选读）

```bash
# 1. 装 MSYS2 全套（pacman 是它的包管理器）
#    https://www.msys2.org/ 下载安装器
# 2. 在 "MSYS2 UCRT64" 终端里：
pacman -Syu
pacman -S base-devel git python3 \
          mingw-w64-ucrt-x86_64-arm-none-eabi-toolchain \
          mingw-w64-ucrt-x86_64-device-tree-compiler \
          mingw-w64-ucrt-x86_64-libopenssl openssl-devel
# 3. U-Boot（vexpress 是 x86 主机原生可编的目标）
cd u-boot && make vexpress_ca9x4_defconfig && make -j8
# 已知坑①：bc/flex/bison 也在 base-devel 里，缺一个都编不过
# 已知坑②：Windows 路径空格会毁掉 Kbuild —— 源码树必须放在无空格路径
# 已知坑③：mkimage 校验和依赖的 od/dd 与 MSYS 版本有偶发差异，编出的镜像 QEMU 能跑真板未必
```

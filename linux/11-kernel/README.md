# 11-kernel — 内核启动 + 第一个字符设备驱动

> 从"用别人的内核"到"给内核写驱动"。你的 02-gpio/04-uart 经验
> 会以"platform 驱动 + 设备树匹配"的形态复活。

## 学习目标

1. 走通 module 编译/加载/卸载（PC 的 WSL 或 QEMU 板上均可先练）
2. 掌握驱动三件套：`file_operations` / 设备号 / `copy_to_user`
3. 掌握 platform 总线模型：probe ↔ 设备树 compatible 匹配
4. 在内核日志里亲眼看到 probe 被调用、读到设备树属性

## 分步操作

```bash
# A. 热身：hello 模块（在 WSL 里就能跑！内核模块无硬件依赖）
cd drivers/hello
make KDIR=/lib/modules/$(uname -r)/build     # 编
sudo insmod hello.ko                         # 装
dmesg | tail                                  # 看 printk 输出
sudo rmmod hello                              # 卸
make clean

# B. 进阶：dt-hello —— 设备树驱动的钥匙实验
#    1) 编译 10-device-tree/dts/my-leds.dts 里的 bsp-hello 节点到 dtb
#    2) QEMU 起内核 → insmod dt_hello.ko
#    3) dmesg 看到：probe! message="hello from device tree!" count=42
#       ——设备树里的数据被驱动读出来了，钥匙开锁！

# C. 终极：dt-led —— gpio-leds 接管你的 LED
#    （真板：echo heartbeat > /sys/class/leds/red/trigger 看灯变心跳）
```

## 驱动骨架对照表（阶段一 ↔ 内核）

| 你写过的 | 内核驱动里的形态 |
|---|---|
| `gpio_init()` 配模式 | `devm_gpiod_get()` + gpiod 子系统自动配 |
| `BSRR` 原子写 | `gpiod_set_value()`（底层已是线程安全）|
| `board.h` 极性宏 | **设备树 GPIO_ACTIVE_LOW**（驱动代码零极性判断！）|
| `uart_putc` | tty 子系统 + `uart_write_wakeup` |
| main 里 `if (flag)` 轮询 | 中断回调 → waitqueue / workqueue |

**顿悟点**：内核驱动比裸机 BSP 代码更少——因为"知识"全部进了设备树和子系统，驱动只剩业务逻辑。这是你第 7 课"架构分层"思想的工业级体现。

## 源码导读（drivers/ 目录）

- `hello.c` —— 模块三要素：init/exit/module_init/module_init 宏、printk 分级
- `dt_hello.c` —— platform_driver 注册、of_property_read_string/u32、probe/exit 生命周期
- `dt_led.c` —— led classdev + gpiod，对照 stage-1 的 led.c 全部"消失"的实现

## 思考题

1. `copy_to_user` 为什么必须？内核地址直接解引用用户指针会怎样？
2. probe 里 `devm_` 前缀的函数族好在哪？（自动逆操作，防泄漏）
3. 中断上半部为什么不能睡眠？下半部（workqueue）为什么可以？

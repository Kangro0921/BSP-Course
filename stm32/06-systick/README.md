# 06-systick — SysTick 全局节拍

**目标**：让系统拥有"时间"——1ms 节拍、非阻塞调度、抗回绕延时。

## 核心知识点

- SysTick = Cortex-M 内核自带 24 位倒计时器：`LOAD=71999` → 每 1ms 中断一次
- **非阻塞主循环模式**（RTOS 时间片雏形）：三件事各查各的表，互不"睡死"
- **抗回绕惯用法**（面试必考）：`while ((s_ticks - start) < ms)` 无符号减法天然模运算
- ISR 一行 `s_ticks++`：全局毫秒时基诞生
- busy_delay 与 delay_ms 的本质区别：前者空转烧 CPU，后者看表可插队

## 编译与烧录

```bash
make
openocd … -c "program build/blink.elf verify reset exit"
```

## 上板验证

- 红灯精确 500ms 心跳（比 busy_delay 时代的"约 0.3 秒"更准）
- 串口每秒打印 `uptime = x.xxx s`（毫秒级时间戳）
- 按 WK_UP 绿灯翻转 + 打印计数（复用第 5 课）

## 思考题（答案在 day02-notes §7）

1. 无符号减法为什么天然抗回绕？
2. SysTick 单次最长延时多少（24 位/72MHz）？
3. 主循环干重活会丢节拍吗？丢的是什么？（RTOS 伏笔）

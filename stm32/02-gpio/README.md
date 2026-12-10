# 02-gpio — BSP 分层架构诞生

**目标**：把第 1 课的"一锅端"代码重构为四层 BSP，从此换板只改一个文件。

## 四层架构（依赖只许向下）

```
 main.c          应用层：只说"红灯亮"
 led.c/.h        板级驱动：极性翻译（亮灭 ↔ 电平）
 gpio.c/.h       芯片驱动：CRL/CRH/BSRR 寄存器操作
 stm32f103.h     芯片层：寄存器定义
 board.h         板级配置：LED0=PB5 红 / LED1=PE5 绿（换板只改这）
```

## 知识点

- GPIO 8 种模式速查表（CNF×MODE 组合）→ day02-notes §补
- BSRR 原子写 vs ODR 读-改-写的竞态
- 枚举值即寄存器值的设计技巧（gpio_mode_t）
- Makefile 多文件工程：`-Ibsp` 头文件路径 + `VPATH` + `$(notdir)` 扁平化 .o

## 编译与烧录

```bash
make
openocd … -c "program build/blink.elf verify reset exit"
```

## 上板验证

红绿 **交替**闪烁（与第 1 课的同步闪一眼区分）。

## 思考题（答案在 day02-notes §7）

1. `gpio_toggle` 的竞态与无竞态写法？
2. 构造一个 BSRR 必要性的中断踩踏场景？
3. 换"高电平点亮、PA8/PD2"的板子要改几行？

# 03-clock — 时钟树：8MHz → 72MHz 超频

**目标**：理解 MCU 的"心血管系统"，亲手把主频超 9 倍并肉眼验证。

## 核心文件

- `bsp/rcc.c` — 时钟切换五步曲（这是所有 MCU 时钟驱动的通用范式）：
  ① FLASH 等待周期 WS=2（必须最先！）→ ② HSEON/等 HSERDY →
  ③ 配分频+PLL×9 → ④ PLLON/等 PLLRDY → ⑤ SW 切换/等 SWS
- `main.c` — 四阶段对照实验：慢闪 3 轮 → 超频 → 同延时快闪 3 轮 → ×9 补偿循环

## 时钟树结果

```
 HSE 8MHz ×9 = SYSCLK 72MHz
   ├─ AHB  ÷1 = 72MHz（CPU/SRAM）
   ├─ APB2 ÷1 = 72MHz（GPIO/USART1）
   └─ APB1 ÷2 = 36MHz（硬件上限，不是选择）
```

## 编译与烧录

```bash
make
openocd … -c "program build/blink.elf verify reset exit"
```

## 上板验证

慢速交替闪 3 轮 → 一瞬黑暗 → **快 9 倍**闪 3 轮 → 恢复正常节奏循环。
时序变化肉眼可辨 = 时钟切换成功的物理证据。

## 思考题（答案在 day02-notes §7）

1. WS 晚设会怎样（为什么可能变"砖"）？
2. HSE vs HSI 倍频都能到 72M，串口为什么必须 HSE？
3. 三处死等无超时，晶振虚焊卡在哪一行？真实产品怎么兜底？

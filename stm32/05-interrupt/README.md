# 05-interrupt — NVIC / EXTI 外部中断

**目标**：打通"引脚电平跳变 → 硬件自动调用你的函数"全链路，掌握 ISR 纪律。

## 信号路径

```
 WK_UP(PA0) → AFIO.EXTICR 路由 → EXTI0 线 → 上升沿检测
            → PR 挂起(写1清除) → NVIC(ISER 使能) → EXTI0_IRQHandler
```

## 核心知识点

- **弱符号覆盖**：startup 里 `.weak EXTI0_IRQHandler`，main.c 定义同名函数即接管——名字一字不差
- **ISR 三原则**：短（只记事件）/ 清挂起（PR 写 1，不清=中断风暴）/ 共享变量 volatile
- Cortex-M 硬件自动压栈 8 寄存器 → ISR 可以是普通 C 函数
- F1 特色：EXTI 端口路由在 AFIO（F4 叫 SYSCFG），AFIO 时钟必须开

## 编译与烧录

```bash
make
openocd … -c "program build/blink.elf verify reset exit"
```

## 上板验证

- 红灯心跳闪（证明主循环活着）
- **按一下 WK_UP → 绿灯翻转一次**，串口（如接了）打印计数
- ⚠️ 按键引脚按精英/战舰板标准写为 WK_UP=PA0（按下为高）。若按了没反应：先用 `gpio_read` 轮询打印确认引脚号，不符则改 `board.h`——这正是节奏编码诊断法的用武之地

## 思考题（答案在 day02-notes §7）

1. 为什么 ISR 里不能 printf？
2. 不清 PR 会发生什么？名字打错会怎样？
3. EXTI0 与低优先级中断同时到，谁先执行？同级能互抢吗？

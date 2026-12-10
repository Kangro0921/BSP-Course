# 📘 学习笔记 · 第 2 天（2026-12-10）图解版 —— 第 3~7 课

> 一天写完阶段一全部剩余课程：时钟树 → 串口 → 中断 → 时间 → 架构。
> 每课代码在 `stm32/03-clock` ~ `stm32/07-arch`，均已编译通过并推送 GitHub。
> 图为字符画，VS Code 按 `Ctrl+Shift+V` 阅读最佳。

---

## 0️⃣ 成果一览

```
 ✅ 03-clock     时钟树：8MHz → 72MHz 超频（对照实验上板验证）
 ✅ 04-uart      USART1 + 自制迷你 printf（不依赖 C 库）
 ✅ 05-interrupt NVIC/EXTI：按键中断翻转 LED（弱符号覆盖实战）
 ✅ 06-systick   1ms 全局节拍：非阻塞心跳 + 抗回绕延时
 ✅ 07-arch      BSP 架构整合：模块全就位 + 移植指南
 ✅ dev 分支全程逐步提交推送 GitHub
```

| 本日踩坑实录 | 解读 |
|---|---|
| Makefile 漏加 uart.c → `unsupported relocation` | 链接器把"调用未定义符号"报成重定位错误，**先看 undefined reference 再慌** |
| uart.c 忘 include gpio.h | `-Wimplicit-function-declaration` 提前预警 |
| SysTick 宏漏定义 | 头文件没写全就编译——宏名报错一目了然 |

**教训：先编译验证，再 commit push**（本日两次把带病代码推上去了）。

---

## 1️⃣ 第 3 课：时钟树 —— 给芯片换心脏

### 1.1 时钟树全景

```
 外部晶振 8MHz (HSE) ──┐   精度 ±20ppm ★主选（正点原子板上金属圆柱）
                       ├──▶┌────────┐
 内部 RC 8MHz (HSI) ───┘   │ PLL ×9 │ ──▶ SYSCLK 72MHz
 精度 ±1%，芯片自带         └────────┘         │
                                               ├─▶ AHB  ÷1 ─▶ 72MHz（CPU/SRAM/DMA）
                                               ├─▶ APB2 ÷1 ─▶ 72MHz（GPIO/USART1/ADC）
                                               └─▶ APB1 ÷2 ─▶ 36MHz（USART2-5/TIM2-7）
```

- **PLL（锁相环）= 倍频器**：8MHz × 9 = 72MHz（芯片上限）
- **APB1 ÷2 不是选择，是硬规定**：APB1 总线上限 36MHz
- **HSE vs HSI**：RC 振荡器温漂 ±1%，晶振 ±20ppm——串口波特率靠时钟精度，所以必须 HSE

### 1.2 FLASH 等待周期：超频前必须铺路

```
 CPU 取指令速度  ▶▶▶▶▶▶▶▶  72MHz
 FLASH 读出速度  ▶▶▶        慢！

 不插等待周期 = 取到"半截指令" = 立即跑飞
 解法：FLASH->ACR 设 WS=2（72MHz 区间），72MHz 区间查手册表格
 ⚠️ 必须在切换 SYSCLK 之前设好，顺序颠倒 = 灾难（见思考题）
```

### 1.3 切换五步曲（rcc.c 骨架，时钟驱动通用范式）

```
 ① FLASH->ACR = WS2 + 预取      ── 铺路（必须最先）
 ② HSEON → 死等 HSERDY          ── 晶振起振（µs 级）
 ③ CFGR = 分频 + PLL×9 配置     ── PLL 未开时改配置才安全
 ④ PLLON → 死等 PLLRDY          ── 72MHz 稳定输出
 ⑤ SW=PLL → 死等 SWS 翻转       ── 下一条指令起 CPU = 72MHz 🚀
```

**范式：开 → 等就绪标志 → 下一步**。真实产品要加超时回退（见思考题）。

### 1.4 对照实验设计（main.c 四阶段）

```
 阶段 1   8MHz 慢速闪 3 轮          ~0.3s/拍（肉眼可数）
 阶段 2   切换 72MHz（黑暗一瞬）
 阶段 3   同样延时数字闪 3 轮        快 9 倍！（≈0.033s/拍）
 阶段 4   延时 ×9 补偿，正常节奏循环  恢复观感
```

> 同一个 busy_delay(500000)，时钟 8→72MHz 后耗时 1/9 —— 时钟的物理证据。

---

## 2️⃣ 第 4 课：USART1 —— 自己写 printf

### 2.1 串口帧格式（115200-8-N-1）

```
 空闲    起始  D0 D1 D2 D3 D4 D5 D6 D7  停止   空闲
 ─────┐     ┌──┬──┬──┬──┬──┬──┬──┬──┐  ┌───────
  高  │ 低  │  │  │  │  │  │  │  │  │  │ 高
       └─────┴──┴──┴──┴──┴──┴──┴──┴──┴──┘
 一字节 = 10 位 → 115200/10 = 11520 字节/秒
```

### 2.2 波特率计算（BRR 寄存器）

```
 波特率 = fCK / (16 × USARTDIV)          USARTDIV：12.4 位定点数

 例：fCK=72MHz, 波特率=115200
   USARTDIV = 72000000 / (16 × 115200) = 39.0625
   BRR 寄存器值 = USARTDIV × 16 = 625 = 0x271
                （整数部分 39 在 [15:4]，小数 0.0625×16=1 在 [3:0]）

 代码一行：BRR = (fCK + 波特率/2) / 波特率    ← 四舍五入防误差
 验证：72M/115200 = 625 = 0x271 ✓（ datasheet 标准值）
```

### 2.3 轮询收发流程

```
 发送 putc(c)：                       接收 getc()：
   while (!SR.TXE) 等待;                while (!SR.RXNE) 等待;
   DR = c;                              return DR;
        │                                    │
        ▼                                    ▼
  TXE=发送寄存器空                    RXNE=收到字节（读 DR 自动清）
  TC=完全发完（移位器也空）            读慢了会 ORE 溢出错
```

### 2.4 迷你 printf 架构（-nostdlib 下不能依赖 libc）

```
 uart_printf(fmt, ...) ──┬── 普通字符 ──▶ uart_putc
                         ├── '%' ──▶ 查下一个字符：
                         │     d/u/x ──▶ 数字转字符串（除基取余+倒序）
                         │     c     ──▶ putc
                         │     s     ──▶ puts
                         │     %%    ──▶ 输出 '%'
                         └── va_arg(ap, type) 逐个取出可变参数
```

- `\n` 自动补 `\r`（串口世界行尾 = \r\n）
- 负数处理：先打 `-` 再按绝对值打（⚠️ INT_MIN 取负会溢出，见思考题）

---

## 3️⃣ 第 5 课：中断体系（NVIC / EXTI）

### 3.1 信号路径全景（按键 → ISR）

```
 按键引脚 ──▶ AFIO.EXTICR ──▶ EXTI 线 ──▶ 边沿检测 ──▶ PR 挂起 ──▶ NVIC ──▶ ISR
 (GPIO 输入)   端口路由表        (线0~15)    RTSR/FTSR   (写1清除)   (ISER)   (你的函数)
      ▲            ▲                          ▲                      ▲
 GPIO_MODE_INPUT_PD  AFIO 时钟也要开！       选上升/下降沿       IRQ 号=向量表位置
 (下拉：不按时为低)   (F1 特色，F4 叫 SYSCFG)                    EXTI0 = 6
```

### 3.2 Cortex-M 异常处理机制（硬件自动化的部分）

```
 中断到达瞬间，硬件自动完成（不用你写一行代码）：
 ┌──────────────────────────────────────────┐
 │ 1. 把 xPSR/PC/LR/R12/R3/R2/R1/R0 压入栈   │ ← 8 个寄存器自动保护
 │ 2. 从向量表取 ISR 地址装入 PC              │
 │ 3. LR = EXC_RETURN（返回专用魔法值）        │
 └──────────────────────────────────────────┘
 ISR 返回：bx lr（EXC_RETURN 触发硬件自动出栈恢复）
 → 这就是"为什么 ISR 可以直接是普通 C 函数"
```

### 3.3 弱符号覆盖实战（startup 的 .weak 设计终于闭环）

```
 startup.s：.weak EXTI0_Handler → 默认指向 Default_Handler(死循环)
 main.c  ：void EXTI0_IRQHandler(void) { ... }   ← 名字一字不差！
 链接器   ：发现强定义 → 覆盖弱定义 → 中断进来执行你的函数 ✅
 名字打错一个字母 → 没覆盖 → 按键进死循环 → "程序卡死"的经典翻车
```

### 3.4 ISR 三原则

```
 ┌─────────────────────────────────────────────┐
 │ ① 短！只记事件，重活留给主循环                 │
 │    （printf 在 ISR 里 = 自旋 87µs/字符 = 罪恶）│
 │ ② 清挂起标志（EXTI->PR 写 1 清除！）           │
 │    不清 = 出 ISR 立即重进 = 中断风暴           │
 │ ③ 共享变量加 volatile                          │
 │    （否则主循环读的是寄存器缓存的旧值）          │
 └─────────────────────────────────────────────┘
```

---

## 4️⃣ 第 6 课：SysTick —— 系统有了"时间"

### 4.1 工作原理

```
        LOAD = 71999（72MHz/1000 - 1）
             │
             ▼
   ┌──────────────────┐
   │ VAL: 71999 → … → 1 → 0 │ ──归零──▶ COUNTFLAG 置位 + 进中断
   └──────────────────┘            │                s_ticks++
              ▲                    │                （ISR 一行：s_ticks++）
              └────── 硬件自动重装 ──┘
   结果：每 1ms 一次中断，全局毫秒时钟诞生
```

### 4.2 非阻塞主循环模式（RTOS 时间片的雏形）

```c
 for (;;) {
     now = systick_ms();
     if (now - last_blink >= 500) { led0_toggle(); last_blink = now; }  /* 查表 */
     if (now - last_sec   >= 1000) { printf(...);     last_sec = now;   }
     /* 互不阻塞：心跳/打印/按键各自按自己的节奏走 */
 }
```

对比 busy_delay：主循环被"睡死"，任何事件都要等睡醒。

### 4.3 抗回绕延时（面试必考惯用法）

```
 s_ticks 是 uint32：49.7 天后溢出回绕到 0。
 笨写法：if (s_ticks >= start + ms)   ✗ 回绕瞬间判断全错
 正解：  while (s_ticks - start < ms) ✅ 无符号减法天然模运算，
         无论回绕与否，差值恒等于真实流逝时间
```

---

## 5️⃣ 第 7 课：BSP 架构整合（发布版）

### 5.1 最终目录（07-arch，目录即文档）

```
 07-arch/
 ├── startup.s ──┐ 地基：芯片不换就永不动
 ├── .ld ────────┘
 ├── Makefile            全模块一键编译（2100 字节成品）
 ├── main.c              应用层：只有业务，没有寄存器
 └── bsp/
     ├── stm32f103.h     芯片层（全外设定义）      ◀── 换芯片重写
     ├── rcc.c/.h        时钟驱动
     ├── gpio.c/.h       GPIO 驱动                ├── 换芯片重写
     ├── uart.c/.h       串口驱动                 │   （接口不变）
     ├── exti.c/.h       中断驱动                 │
     ├── systick.c/.h    节拍驱动                 ┘
     ├── led.c/.h        板级 LED 驱动
     └── board.h         板级参数                 ◀── 换板只改这
```

### 5.2 依赖铁律

```
 main ──▶ led/uart/systick ──▶ gpio/exti/rcc ──▶ stm32f103.h
   │                                                  ▲
   └─────────────── board.h ──────────────────────────┘
   向下单向；平级协作可接受（uart 调 gpio 做引脚配置）；
   严禁下层 include/调用 上层
```

### 5.3 移植速查

```
 换板子（同芯片）：
   ① 改 board.h（引脚/极性/波特率）
   ② 上板验证（LED 扫描法 / 节奏编码法）
   ③ main.c 零改动重编译

 换芯片（如 F103→F407）：
   ① stm32f103.h → 全新寄存器定义
   ② rcc/gpio/uart/... 实现重写，接口签名不变（上层无感）
   ③ startup/.ld 重做（向量表长度/内存大小都变了）
   ④ board.h/main.c 基本不动
```

### 5.4 阶段二映射预告

| 裸机 BSP | ARM Linux BSP 对应物 |
|---|---|
| stm32f103.h 寄存器定义 | 设备树 .dts + 内核头 |
| gpio/uart 驱动 | 内核 pinctrl/serial 驱动 |
| board.h 板级参数 | 设备树板级节点 |
| main.c 应用 | 用户态程序 / init |

---

## 6️⃣ 调试实战复盘（本日真实翻车两连）

```
 翻车 1：Makefile 漏加 uart.c
   报错：undefined reference + "Unknown destination type (ARM/Thumb)"
        + dangerous relocation: unsupported relocation
   破案：① 先找 undefined reference（根因）② 再看 relocation（它是
        对未定义符号 THM_CALL 的连锁报错）
   教训：报错要看全、从第一条开始；拷贝 Makefile 后必查 SRCS 清单！

 翻车 2：uart.c 忘 include gpio.h
   报错：implicit declaration of function 'gpio_init'
   教训：implicit declaration 在 -O2 下可能悄悄通过编译，
        64 位指针截断成 32 位 → 运行期诡异行为。warning 不是建议，是判决。

 流程教训：两次"先 commit push 再发现编译错"——
   正确顺序永远是：编译 ✅ → commit → push
```

---

## 7️⃣ 思考题 · 全部答案

### 第 2 课（欠账清偿）

1. **toggle 竞态**：主循环与中断同时 `ODR^=` 同一位 → 读-改-写交错 → 丢一次翻转。BSRR 本身不能"读 ODR 再写"，所以无竞态 toggle 只有两条路：**临界区**（`__disable_irq()/__enable_irq()` 包住翻转）或软件影子变量记录上次状态。
2. **BSRR vs ODR**：构造场景——主循环正在"读 ODR → 置 LED0 位 → 写回"三步之间，中断进来点亮同端口的 LED1（BSRR 一次写完成）。中断返回后主循环把旧 ODR 写回 → **LED1 的点亮被覆盖吞掉**。BSRR 天然免疫（只动目标位）。
3. **换板移植**：只改 `board.h` 4 行（两颗 LED 的 PORT/PIN/极性宏）。main.c 不动的理由：应用只说"亮/灭"，极性判断在 led.c 里查 board.h 完成——**变化被隔离在唯一描述"这块板"的文件里**。

### 第 3 课

1. **WS 后设会怎样**：切换瞬间 CPU 以 72MHz 从慢速 flash 取指 → 取到残缺指令 → 跑飞进 HardFault；若飞出可控范围，SWD 可能来不及接管（芯片看似变砖，断电才救得回）。顺序就是安全带，必须先系。
2. **HSE vs HSI 倍频都能到 72M，差在哪**：精度。HSI 是 RC 振荡器 ±1% 且随温度漂；串口波特率容差约 ±2~3%，长文传输丢字节。晶振 ±20ppm 稳如狗。→ 凡是与"时间"有关的外设（UART/I2C/USB）必须 HSE。
3. **晶振虚焊卡在哪**：`while (!(RCC->CR & RCC_CR_HSERDY));` 第一处自旋。兜底：自旋加超时计数，超时退回 HSI 继续运行并置错误标志（ST 还提供硬件级 CSS——时钟安全系统，HSE 失效自动切 HSI）。

### 第 4 课

1. **BRR=625 而 USARTDIV=39.0625**：BRR 是 12.4 定点编码，值 = USARTDIV×16 = 39.0625×16 = 625（整数 39 在高 12 位，小数 ×16=1 在低 4 位）。
2. **轮询发送 100 字节代价**：100×10bit/115200 ≈ 8.7ms，CPU 全程自旋等 TXE。中断版（TXEIE+缓冲区）或 DMA 版可把这 8.7ms 还给主循环——数据量大了必须换。
3. **%d 负数先打负号**：直接打印会少负号。而 `v = -v` 对 INT_MIN(-2147483648) 取负**溢出回自身** → 死循环/错值。正解：转 unsigned 后打印（unsigned 范围装得下 INT_MIN 的绝对值）。

### 第 5 课

1. **ISR 里不能 printf**：① 轮询发送每字符自旋 ~87µs，ISR 拖成重型函数；② 主循环 printf 被打断再进 ISR printf = 重入竞争。正解：ISR 置标志/存数据，主循环打印（本项目 main.c 的 flag 模式）。
2. **不清 PR 会怎样**：挂起位保持置位 → 一出 ISR 立即重进 → **中断风暴**，主循环彻底饿死，程序"卡死在按键上"。
3. **优先级**：F1 NVIC 用 IPR 高 4 位（0~15 数字越小越优先）。EXTI0 抢占一切低数字优先级中断；两个同优先级中断同时挂起 → **IRQ 编号小的先执行**（硬件规则），且同级不能互相抢占。

### 第 6 课

1. **无符号减法抗回绕**：模运算性质——无论 s_ticks 溢出与否，`(s_ticks - start)` 的模差恒等于真实流逝毫秒数。有符号/直接比较大小则在回绕瞬间全错。
2. **SysTick 单次上限**：LOAD 24 位 = 16,777,215，÷72000 ≈ **233ms**。更长的延时靠软件累加（每 233ms 一段）或调低节拍频率。
3. **主循环干重活节拍会丢吗**：s_ticks 不会丢（硬件自主计数，中断照常进）；丢的是**事件响应及时性**（心跳/打印被拖延）。这就是为什么重活要么切片、要么交给 RTOS 任务——阶段二/RTOS 伏笔。

### 第 7 课

1. **uart.c 调 gpio_init 违反层次吗**：不违反——两者同为芯片驱动层，平级协作（uart 需要引脚复用配置）。层次禁令针对的是"下层调上层"和"应用细节泄漏进驱动"。更严格的架构可抽 HAL 引脚管理，本项目规模下平级调用是务实选择。
2. **迁到 F407**：动——stm32f103.h 全新、rcc/gpio/uart/exti/systick 实现重写（寄存器完全不同）、startup/ld 重做；接口签名不变——不动——board.h（几乎）、main.c（零改动）。这正是"接口与实现分离"的威力。
3. **设备树解决了 board.h 的什么痛点**：board.h 是**编译期固化**——换板必须重新编译 BSP；设备树是**运行期描述**——同一个内核镜像 + 不同 .dtb 跑不同板子。从"为每块板编译"到"一份内核走天下"，这是 Linux BSP 与裸机 BSP 的本质分野（第 8 课展开）。

---

## 8️⃣ 速查表

```c
 /* 时钟 */  HSE 8MHz ×9 = 72MHz；AHB/1=72M，APB2/1=72M，APB1/2=36M；FLASH WS=2
 /* 串口 */  BRR = fCK/波特率；TXE 可写下一字节；RXNE 可读；DR 读写即收发
 /* 中断 */  AFIO EXTICR 路由 → EXTI IMR/RTSR/FTSR → NVIC ISER；PR 写 1 清除
 /* 时间 */  LOAD = 72000-1 → 1ms 节拍；systick_ms() 全局时基
 /* GPIO */  TX 引脚 = AF_PP；RX 引脚 = FLOAT；按键 = PU/PD 按电路
```

```bash
 # 全部课程位置
 D:\Coding\bsp-course\stm32\{01-minimal,02-gpio,03-clock,04-uart,05-interrupt,06-systick,07-arch}
 # 编译任一课
 make -C <工程目录>
 # 烧录任一课
 openocd … -c "program <工程>/build/blink.elf verify reset exit"
```

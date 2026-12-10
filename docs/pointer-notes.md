# 🧭 指针图鉴 · 裸机 C 指针写法全图解

> 范围：第 1~7 课代码里**出现过的每一种指针写法**，出处全部标注文件行号，可点击跳转。
> 阅读方式：VS Code 打开本文件按 `Ctrl+Shift+V` 看渲染预览。所有图都是字符画。
> 核心比喻贯穿全文：**指针 = 门牌号，解引用 = 按门牌号去敲门。**

---

## 0️⃣ 一句话世界观

```c
uint32_t  x = 42;        /* 普通变量：抽屉，东西在抽屉里        */
uint32_t *p = &x;        /* 指针变量：纸条，纸上写着抽屉的位置   */
```

```
      RAM
  ┌────────┬─────┐
  │ 0x20   │ 42  │ ◀── 抽屉本体（x）
  ├────────┼─────┤
  │ 0x30   │0x20 │ ◀── 纸条（p）：写着"东西在 0x20"
  └────────┴─────┘

  *p  →  看一眼纸条，顺着地址找到抽屉，把 42 拿出来（解引用）
  &x  →  反过来，把"0x20"这个地址抄到纸上（取地址）
  * 和 & 互为逆操作：*&x 就是 x
```

**裸机心法**：MCU 上"操作硬件" = "往指定门牌号的房间搬一个 32 位的字"。
寄存器不是变量，是**地址固定的房间**——指针是你和硅片之间唯一的交通工具。

---

## 1️⃣ 第一式：把数字变成门牌号 —— `(GPIO_TypeDef *) GPIOA_BASE`

全部魔法的第一行，出自 [stm32f103.h:116](../stm32/07-arch/bsp/stm32f103.h#L116)：

```c
#define GPIOA  ((GPIO_TypeDef *) GPIOA_BASE)
              └────类型────┘└─数字─┘
               0x40010800UL 是也
```

拆开看，`(GPIO_TypeDef *)` 这个**强转**干了什么？

```
   转型前                              转型后
┌───────────────┐              ┌───────────────────────────┐
│ 0x40010800     │              │ 0x40010800                │
│ 一个普通数字   │    cast →     │ "一栋 GPIO_TypeDef 房子的  │
│ 谁也不能拿它   │              │  门牌号，可以 -> 敲门"      │
│ 干什么         │              │                           │
└───────────────┘              └───────────────────────────┘
```

**cast 不产生任何指令！** 它只是让编译器换个方式"解读"这个数字。
这个数字早在芯片设计时就焊死在 silicon 里（RM0008 手册存储器映射表），
cast 之后编译器才肯让你对它用 `->`。

编译器视角的真实翻译：

```c
RCC->APB2ENR |= (1UL << 2);
```
```asm
ldr  r0, =0x40021000     ← 把门牌号抄进寄存器 r0（这才是真指令）
ldr  r1, [r0, #0x18]     ← 按门牌号+0x18 敲门，读出 APB2ENR
orr  r1, r1, #4          ← 内存里置位（|= 的读-改-写三步）
str  r1, [r0, #0x18]     ← 写回同一扇门
```

> 🤔 **为什么用宏 `#define`，不用变量？**
> 写成真变量 `static GPIO_TypeDef *GPIOA = (void *)0x40010800;` 也行，
> 但要占 4 字节 RAM，且每次用都得多读一次"指针变量"再间接寻址。
> 宏保证编译器看到的就是常量——直接嵌进指令，RAM 一字节不花。
> 这也是 ST 官方 CMSIS 头文件同款的写法。

> ⚠️ **cast 是"无条件信任"**：`(int *)0x40010800` 编译器照单全收，
> 绝不会检查那里住的是不是 GPIO。指错了门 → 番外篇 HardFault 见。

---

## 2️⃣ 第二式：`->` 背后的地址加法 —— 结构体布局 = 寄存器地图

第一式只解决了"找到楼"，`->` 负责"找到楼里的房间"。

[stm32f103.h:30-38](../stm32/07-arch/bsp/stm32f103.h#L30-L38) 的结构体，
**字段顺序 = 寄存器偏移 = RM0008 手册里的排列**：

```c
typedef struct {
    volatile uint32_t CRL;    /* 0x00  ← 编译器自动安排：第 1 个成员住在 +0x00 */
    volatile uint32_t CRH;    /* 0x04                        +0x04 */
    volatile uint32_t IDR;    /* 0x08                        +0x08 */
    volatile uint32_t ODR;    /* 0x0C                        +0x0C */
    volatile uint32_t BSRR;   /* 0x10                        +0x10 */
    ...
} GPIO_TypeDef;
```

于是 `GPIOA->BSRR` 一步展开到底：

```
GPIOA->BSRR
  = *(volatile uint32_t *)(0x40010800 + 0x10)   ← 门牌号 + 房间偏移
  = *(volatile uint32_t *)0x40010810            ← 和手册 BSRR 地址一字不差！
```

楼里走廊的地图：

```
0x40010800 ┌────────┐ CRL  引脚0~7配置
0x40010804 ├────────┤ CRH  引脚8~15配置
0x40010808 ├────────┤ IDR  输入（读引脚电平）
0x4001080C ├────────┤ ODR  输出
0x40010810 ├────────┤ BSRR ← GPIOA->BSRR 敲的是这扇门
0x40010814 ├────────┤ BRR
0x40010818 └────────┘ LCKR
```

这就是为什么**字段顺序错一位 = 全盘皆输**：把 BSRR 排到 IDR 前面，
你以为在原子置位，其实在改输出数据寄存器——编译、运行都不报错，灯就是不听话。

> 🔧 **防错彩蛋**：现在的 CMSIS 头文件真会加保险丝——
> `_Static_assert(offsetof(GPIO_TypeDef, BSRR) == 0x10, "layout!");`
> 布局错了直接**编译期**报错，不用等烧板子抓瞎。

**两个进阶布局技巧**（都在你的头文件里）：

| 技巧 | 出处 | 干什么用 |
|---|---|---|
| 数组成员一行占 4 个寄存器 | `EXTICR[4]`（[stm32f103.h:82](../stm32/07-arch/bsp/stm32f103.h#L82)）| EXTI 路由表 4 个寄存器连续排布，用数组下标访问 |
| `RESERVED` 占位空房 | `FLASH_TypeDef`、`AFIO_TypeDef` | 手册里"保留"的偏移也得留坑，后面的成员才对得上号 |

---

## 3️⃣ 第三式：`volatile` —— 房间里有只看不见的手

结构体成员全是 `volatile uint32_t`，为什么？先看**事故现场**。

真实代码 [uart.c:44](../stm32/07-arch/bsp/uart.c#L44)：

```c
while (!(USART1->SR & USART_SR_TXE)) {
    /* 自旋等待 */
}
```

设想**去掉 volatile**，编译器会怎么想：

```
编译器内心 OS：
  "SR 这个变量？循环体里没人写它，值不可能变。
   那我读一次就够了——读出来是 0 的话，条件永远为真，
   我贴心地把 while 优化成 if + 死循环/直接跳过……"
                          ↓
                 发送第一个字节就永远卡死
                 （或者一个字节都没等就冲出去了）
```

真相是：**`USART1->SR` 这个房间里住着硬件这只看不见的手**。
串口发送完一个字节，是硬件电路在背后把 TXE 位从 0 改成 1，
编译器根本不知道（它只看得见 C 代码，看不见硅片）。

`volatile` 就是告诉编译器三条家规：

| 家规 | 翻译 |
|---|---|
| 不许删 | 每次源代码写的读写，一条不许少 |
| 不许并 | 连续两次读就是两次读，不许合并成一次 |
| 不许乱序 | 访问顺序不许和它自作聪明的调度混合 |

**你代码里 volatile 的三个岗位：**

| 岗位 | 出处 | 防什么 |
|---|---|---|
| ① 硬件寄存器成员 | [stm32f103.h:31](../stm32/07-arch/bsp/stm32f103.h#L31) 等 | 硬件在背后改房间 |
| ② 延时空转参数 | `busy_delay(volatile uint32_t count)`（[01-minimal/main.c:100](../stm32/01-minimal/main.c#L100)）| 编译器看穿"空转毫无意义"直接删光 |
| ③ 中断/主循环共享变量 | `static volatile uint32_t key_count`（[07-arch/main.c:16](../stm32/07-arch/main.c#L16)）| `key_count++` 在 ISR 里发生，主循环不反复读就会永远看不见 |

> 🎓 **进阶认知**：volatile 只保证"每次都真读真写"，
> **不保证读-改-写三步是一个原子动作**。所以 [gpio.c:53-56](../stm32/07-arch/bsp/gpio.c#L53-L56)
> 的 `ODR ^=` 注释写着"非原子，中断场景需临界区"——
> 硬件厂商给的原子通道是 BSRR（写 1 生效，一步到位）。

---

## 4️⃣ 第四式：先选门，再敲门 —— `volatile uint32_t *cr = &port->CRL`

真实代码 [gpio.c:19-26](../stm32/07-arch/bsp/gpio.c#L19-L26)：

```c
void gpio_init(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode)
{
    volatile uint32_t *cr = (pin < 8) ? &port->CRL : &port->CRH;
    uint32_t shift = (uint32_t)(pin % 8) * 4;

    *cr &= ~(0xFUL << shift);          /* 先清 4 位            */
    *cr |=  ((uint32_t)mode & 0xFUL) << shift;   /* 再写新值   */
```

逐句拆解。**`&port->CRL` 是取地址**——把某扇门的门牌号抄到纸条上：

```
   port（门牌号，比如 0x40010800）
        │
        ├── &port->CRL ──▶ 纸条写着 0x40010800  ┐
        │                                        ├─ 三目 ? : 挑一张
        └── &port->CRH ──▶ 纸条写着 0x40010804  ┘
                                                 │
                              cr = 挑中的那张纸条 ◀┘

   *cr &= ~(...)   ──▶ 按纸条敲门，对屋里 32 位做"读-改-写"
```

- `&` 取地址、`*` 解引用，方向相反：`*&port->CRL` 就转回 `port->CRL`
- **为什么这么写？** CRL 管引脚 0~7、CRH 管引脚 8~15，选哪个**运行时才知道**。
  没有指针就得写 `if/else` 两份完全相同的代码；有了指针，"选房间"变成
  "选纸条"，后面的读写代码只写一遍。**指针消灭了 if/else 复制粘贴。**

> 🧪 **动手实验**：在 gdb 里验证
> `p/x &GPIOA->CRH` → 输出 `0x40010804`，正好比 GPIOA 大 4——
> 结构体偏移在这里变成了看得见的数字。

---

## 5️⃣ 第五式：卡片上抄了两个门牌号 —— `led_desc_t`

第 1 课的盲扫 LED，每张"卡片"就是一个**揣着指针的结构体**
（[01-minimal/main.c:78-90](../stm32/01-minimal/main.c#L78-L90)）：

```c
typedef struct {
    GPIO_TypeDef        *port;   /* 门牌号①：这栋楼在哪（GPIO_TypeDef*）*/
    volatile uint32_t   *cr;     /* 门牌号②：楼里哪扇配置门（寄存器地址）*/
    uint32_t             shift;  /* 普通数字：4 位配置域从第几位开始      */
} led_desc_t;
```

一张卡片长这样（以 PB5 为例）：

```
        leds[1] 这张卡片
  ┌─────────────────────────────┐
  │ port:  0x40010C00 (GPIOB 楼) │
  │ cr:    0x40010C00 (CRL 那扇门)│ ◀─ 没错，这栋楼的第一扇门
  │ shift: 20                    │
  └─────────────────────────────┘
```

### 5.1 两级间接的 `*d->cr`

[main.c:117-118](../stm32/01-minimal/main.c#L117-L118)：

```c
*d->cr &= ~(0xFUL << d->shift);
```

`->` 优先级比 `*` 高，所以这句等价于 `*(d->cr) &= ...`，要拐**两道弯**：

```
d ──▶ 卡片 ──d->cr──▶ 纸条 ──*──▶ 敲门 ──▶ 寄存器房间
 第1弯：从卡片里翻出纸条
 第2弯：按纸条上门牌号敲门
```

### 5.2 指针比较：门牌号对门牌号

[main.c:96](../stm32/01-minimal/main.c#L96)：

```c
return d->shift / 4 + (d->cr == &d->port->CRH ? 8 : 0);
```

`d->cr == &d->port->CRH` 在比什么？**两个门牌号是不是同一扇门**。
d->cr 存的是 CRL 或 CRH 的地址，`&d->port->CRH` 现算出 CRH 的地址，
相等就说明这卡片登记的是高 8 位引脚，编号要 +8。指针不仅能"敲门"，
还能当"身份证"来比对。

### 5.3 数组卡片堆

```c
sizeof(leds) / sizeof(leds[0])     /* 数卡片有几张 */
&leds[i]                           /* 取第 i 张卡片的地址 */
```

数组是一排连续的房间，`leds[i]` 就是"从首地址数过第 i 张卡片"——
数组下标本质是指针算术的语法糖。

---

## 6️⃣ 第六式：门牌号当"对象"传 —— `GPIO_TypeDef *port` 参数

第 2 课之后的所有 BSP 驱动，函数签名长这样（[gpio.h:26-30](../stm32/07-arch/bsp/gpio.h#L26-L30)）：

```c
void gpio_init(GPIO_TypeDef *port, uint8_t pin, gpio_mode_t mode);
```

调用时（[uart.c:25](../stm32/07-arch/bsp/uart.c#L25)）：

```c
gpio_init(GPIOA, 9, GPIO_MODE_AF_PP_2M);   /* 串口 TX */
gpio_init(GPIOA, 10, GPIO_MODE_INPUT_FLOAT); /* 串口 RX */
```

**`GPIOA` 这个宏本身就是个指针值**——传参传的就是那张门牌号纸条的**复印件**。
一份 `gpio_init` 代码，服务 5 栋楼：

```
                    ┌── gpio_init(GPIOA, …) ──▶ A 楼开门
  应用层            ├── gpio_init(GPIOB, …) ──▶ B 楼开门
   │  只认识"端口"   ├── gpio_init(GPIOC, …) ──▶ C 楼开门
   ▼                └── …
  同一份函数代码
```

这就是 **C 语言的面向对象**：`port` 参数 ≈ C++ 里隐身传递的 `this` 指针。
没有它，每个端口都得复制一份 `gpio_init_A` / `gpio_init_B` / …。

**传值 vs 传指针的账本**：

| 方式 | 过栈内容 | 后果 |
|---|---|---|
| `gpio_init(GPIO_TypeDef port, …)` 传结构体 | **28 字节拷贝** | 慢，而且**改的是副本**，硬件纹丝不动 ❌ |
| `gpio_init(GPIO_TypeDef *port, …)` 传指针 | **4 字节门牌号** | 函数顺着门牌号直接操作硬件 ✓ |

> 🎓 **加分题**：只读的函数可以加 `const`：
> `uint8_t gpio_read(const GPIO_TypeDef *port, …)`
> ——"我这函数保证不写这栋楼"。谁手滑写 `port->ODR = …` 直接编译报错。
> （const 在这儿是"程序员承诺"，硬件当然还是可以自己改自己的房间。）

---

## 7️⃣ 第七式：内核外设的裸数字门牌 + 数组下标即偏移

[stm32f103.h:126-127](../stm32/07-arch/bsp/stm32f103.h#L126-L127) 画风突变：

```c
#define NVIC    ((NVIC_TypeDef *) 0xE000E100UL)   /* 连 _BASE 都懒得套了 */
#define SYSTICK ((SysTick_TypeDef *) 0xE000E010UL)
```

为什么这两个不走 `PERIPH_BASE + 一层层偏移` 的链条？因为它们**不是 ST 的外设**——
NVIC 和 SysTick 是 **ARM 内核自带的**，住在 0xE0000000 起的"内核私有区"。
地址写死在《ARMv7-M 架构手册》里，**连 ST 都无权改动**，直接抄数字最诚实。

### 7.1 数组成员：下标就是地址偏移

NVIC 结构体里全是数组（[stm32f103.h:98-105](../stm32/07-arch/bsp/stm32f103.h#L98-L105)）：

```c
volatile uint32_t ISER[8];   /* 中断使能，64 位宽的"开关墙" */
volatile uint32_t IPR[59];   /* 每个中断一个优先级字节       */
```

数组在结构体里**连续排布**，于是下标计算有魔力：

```
NVIC->IPR[6]  =  0xE000E400 + 6 × 4  =  0xE000E418
                 └─ 基址 ──┘  └─下标×成员大小┘
```

真实用法（[exti.c:55](../stm32/07-arch/bsp/exti.c#L55)）：

```c
NVIC->ISER[irq / 32] = 1UL << (irq % 32);
```

ISER 是 32 位一格的开关墙：61 个中断 ÷ 每格 32 位 →
**用哪个字**（`irq/32`）和**字里哪一位**（`irq%32`），一次下标 + 一次移位，
硬件手册里的表就这么翻译成了 C。

### 7.2 指针加法自带"单位换算"

```c
uint32_t *p = …;
p + 1;        /* 地址实际加了 sizeof(uint32_t) = 4 字节！ */
```

指针不是整数，是**带尺子的整数**：加 1 = 前进"一个成员"的距离。
这就是为什么数组下标 `a[i]` 和指针算术 `*(a + i)` 是同一个东西。

> 🎁 **彩蛋对照**：启动文件里 [startup_stm32f103.s:226-227](../stm32/07-arch/startup_stm32f103.s#L226-L227)
> ```asm
> ldr  r3, [r2], #4    /* 读 [r2] 处 4 字节，然后 r2 += 4 —— 汇编版 *p++ */
> str  r3, [r0], #4
> ```
> Reset_Handler 搬 .data 段的循环，就是最赤裸的"指针走一步、搬一个字"。

---

## 8️⃣ 第八式：最古老的函数指针 —— 中断向量表

前面七式玩转的都是"数据指针"。还有一类指针指向**代码**。

[startup_stm32f103.s:27-44](../stm32/07-arch/startup_stm32f103.s#L27-L44)：

```asm
g_pfnVectors:
    .word   _estack                  /* [ 0] 初始栈顶（是个数据地址）   */
    .word   Reset_Handler           /* [ 1] ← 这是个函数地址！         */
    .word   HardFault_Handler       /* [ 3] …                          */
    .word   EXTI0_IRQHandler        /* [21] IRQ6 的入口                */
```

**函数名本身就是地址**（C 里数组名退化为指针，函数名退化为函数指针）。
`.word Reset_Handler` 意思是"把 Reset_Handler 这段代码的门牌号填进表里"。
用 C 翻译这张表就是：

```c
void (* const vectors[])(void) = {   /* 一排函数指针！ */
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    ...
};
```

**是谁在"解引用"这些函数指针？是硬件本身：**

```
EXTI0 按键中断发生（IRQ 号 = 6）
        │
        ▼
硬件自动查表：第 16+6 = 22 格
        │
        ▼
取出里面的函数地址 → 装进 PC → CPU "跳"过去执行
        │
        ▼
相当于硬件替你干了：  (*vectors[22])();
```

### 8.1 弱符号 = 链接期的"指针替换"

[startup_stm32f103.s:127-130](../stm32/07-arch/startup_stm32f103.s#L127-L130)：

```asm
.macro WEAK_DEFAULT handler
.weak      \handler                  /* 我这个定义是"占位照片" */
.thumb_set \handler, Default_Handler /* 先都指到死循环        */
.endm
WEAK_DEFAULT EXTI0_IRQHandler        /* 第 148 行 */
```

占位照片可以**被同名真身覆盖**。你在 [07-arch/main.c:18-24](../stm32/07-arch/main.c#L18-L24)
写了：

```c
void EXTI0_IRQHandler(void)          /* 强符号，顶掉弱定义 */
{
    if (EXTI->PR & (1UL << 0)) {
        EXTI->PR = (1UL << 0);       /* 写 1 清挂起标志 */
        key_count++;
    }
}
```

链接器一看：两个 `EXTI0_IRQHandler`？**强符号胜出**，向量表那格绑定的
就是你的函数。你没有写的 EXTI4_IRQHandler 则沿用占位照片 → Default_Handler 死循环。

> ⚠️ 呼应 startup 注释（第 117-118 行）：**"使能了中断却没写处理函数"程序卡死**，
> 不是玄学——中断真来了，跳进向量表第 N 格，格子里是死循环的地址。

> 🔮 **伏笔**：C 里显式的函数指针变量（`void (*cb)(void)` 存回调）本课程还没用到。
> 到 RTOS/中断下半部，你会天天写"把函数地址登记进别人的表"——原理和向量表一模一样。

---

## 🔥 番外：指针走火现场 —— HardFault

指针没有安全带。解引用一个**不存在的门牌号**（NULL、野地址、
甚至**没开时钟的外设地址**）会怎样？

```
你：   *(uint32_t *)0x00000000 = 1;    ← 敲 0 号房（NULL）
                │
                ▼
总线矩阵：这地址没房！ → 总线错误 BusFault
                │
                ▼
BusFault 没开使能（默认）→ 升级上报 HardFault
                │
                ▼
硬件查向量表第 3 格 → HardFault_Handler → Default_Handler 原地死循环
                │
                ▼
现象：程序"莫名其妙卡死" —— 其实是摔死在了一个你看不见的地方
```

[startup_stm32f103.s:32](../stm32/07-arch/startup_stm32f103.s#L32) 的注释
「野指针/非法地址都进这」说的就是这条路。

> 🕵️ **侦探工具**：HardFault 时进 gdb，
> `p/x *(uint32_t *)0xE000ED28`（SCB->CFSR，错误现场记录仪）
> 能看出是哪种访问翻车。阶段二 Linux 驱动里，oops 报错本质上是同一个故事。

---

## 📋 速查总表

| # | 写法 | 一句话 | 出处 |
|---|---|---|---|
| 1 | `((GPIO_TypeDef *) GPIOA_BASE)` | 数字变门牌号，cast 零开销 | [stm32f103.h:116](../stm32/07-arch/bsp/stm32f103.h#L116) |
| 2 | `port->BSRR` | 门牌号 + 字段偏移 = 寄存器地址 | [stm32f103.h:30-38](../stm32/07-arch/bsp/stm32f103.h#L30-L38) |
| 3 | `volatile uint32_t` | 房间里有只看不见的手，不许优化 | [uart.c:44](../stm32/07-arch/bsp/uart.c#L44) |
| 4 | `volatile uint32_t *cr = &port->CRL` | 先选纸条再敲门，消灭 if/else 复制粘贴 | [gpio.c:21](../stm32/07-arch/bsp/gpio.c#L21) |
| 5 | `*d->cr` | 两级间接：卡片 → 纸条 → 房间 | [01-minimal/main.c:117](../stm32/01-minimal/main.c#L117) |
| 6 | `d->cr == &d->port->CRH` | 指针当身份证：比对门牌号 | [01-minimal/main.c:96](../stm32/01-minimal/main.c#L96) |
| 7 | `gpio_init(GPIOA, …)` | 门牌号当对象传，port ≈ this | [gpio.h:27](../stm32/07-arch/bsp/gpio.h#L27) |
| 8 | `NVIC->ISER[irq / 32]` | 数组下标即偏移，下标×4 就是字节数 | [exti.c:55](../stm32/07-arch/bsp/exti.c#L55) |
| 9 | `.word Reset_Handler` | 向量表 = 函数指针数组，硬件替你解引用 | [startup:29](../stm32/07-arch/startup_stm32f103.s#L29) |
| 10 | `.weak` + 同名覆盖 | 链接期的函数指针替换 | [startup:148](../stm32/07-arch/startup_stm32f103.s#L148) ↔ [main.c:18](../stm32/07-arch/main.c#L18) |

---

## 🎯 自测三题

**Q1**：`USART1->DR = 0x41;` 完整展开后的地址是多少？
（提示：USART1 门牌号在 [stm32f103.h:25](../stm32/07-arch/bsp/stm32f103.h#L25)，DR 偏移在 [stm32f103.h:70](../stm32/07-arch/bsp/stm32f103.h#L70)）

**Q2**：[gpio.c:25-26](../stm32/07-arch/bsp/gpio.c#L25-L26) 里 `*cr` 被解引用了几次？
每次都是"读"还是"写"？为什么 &= 和 |= 不能合成一句？

**Q3**：你在 main.c 里定义了 `EXTI0_IRQHandler`，向量表那格的值是
**什么时候、被谁**改成你的函数地址的？

<details>
<summary>点击看答案</summary>

**A1**：`*(volatile uint32_t *)(0x40013800 + 0x04)` = 敲 **0x40013804** 这扇门。
（顺便：'A' = 0x41，串口助手会收到字母 A）

**A2**：**三次**。`*cr &= ~x` 是一次读 + 一次写（读-改-写），
`*cr |= x` 又是一次读 + 一次写——共 2 读 2 写，其中每条语句单独看是 1 读 1 写。
合成 `*cr = (*cr & ~x) | y` 仍是同样的读改写，**没有变少，也没有变原子**——
中间任何时刻中断插进来改了 cr，都会被你覆盖掉。这就是"非原子"的代价。

**A3**：**链接期**，由**链接器**（ld）改的。
汇编里 `.word EXTI0_IRQHandler` 只是个待填的"符号引用"；
链接器把所有 .o 拼起来时发现 C 代码里的强定义，就把这个符号绑定到
你函数的最终 flash 地址。运行时这张表早已焊死，谁也没动它。
</details>

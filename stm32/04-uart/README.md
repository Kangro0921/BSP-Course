# 04-uart — USART1 串口 + 自制迷你 printf

**目标**：告别"看灯猜状态"，从此有 printf；彻底搞懂波特率从哪来。

## 核心知识点

- 帧格式 115200-8-N-1：每字节 10 位 → 11520 字节/秒
- BRR 波特率计算：`BRR = fCK / 波特率`（72M/115200=625=0x271，12.4 定点编码）
- 轮询收发：TXE 可写 / RXNE 可读
- 迷你 printf：va_arg 可变参数 + 除基取余转字符串（-nostdlib 不能用 libc）
- `\n` 自动补 `\r`（串口终端的行尾约定）

## 编译与烧录

```bash
make
openocd … -c "program build/blink.elf verify reset exit"
```

## 上板验证（需要三样东西）

1. **接线**：板载 USB_232 口（CH340 芯片那条 USB），确认板上 RXD/TXD 跳线帽连到 PA9/PA10
2. **驱动**：插 USB 后设备管理器出现"USB-SERIAL CH340 (COMx)"即 OK；没有就去沁恒官网下 CH340 驱动
3. **终端**：任选其一，打开上面那个 COMx，**115200-8-N-1，无流控**：
   - MobaXterm：Session → Serial → 选 COM 口 → 115200
   - PuTTY：Connection type = Serial → Speed 115200
   - SSCOM/XCOM（正点原子配套）也行

**预期输出**：
```
==============================
 BSP Course - Lesson 4 UART
 SYSCLK = 72MHz, 115200-8-N-1
 hex=beef dec=42 neg=-7 str=hello
==============================
uptime = 0 s
uptime = 1 s   ← LED 同步闪烁
…
```

## 思考题（答案在 day02-notes §7）

1. BRR=625 与 USARTDIV=39.0625 的关系？
2. 轮询发 100 字节 CPU 代价多少？中断/DMA 版好在哪？
3. `%d` 负数先打负号，`v = -v` 对 INT_MIN 有什么坑？

# 01-minimal — 最小裸机工程：从上电到 main

**目标**：不用任何库，从零搭出能上芯片运行的最小工程，看清"main 之前发生了什么"。

## 文件导读

| 文件 | 职责 | 必看行 |
|---|---|---|
| `startup_stm32f103.s` | 向量表（16 内核 + 61 外设项）+ Reset_Handler | 向量表前 2 项、.data 拷贝循环、.weak 宏 |
| `stm32f103.ld` | 内存地图 + 段摆放 | `MEMORY`、`_estack`、`> RAM AT> FLASH`、`_sidata` |
| `main.c` | 寄存器级 LED 扫描（PA8/PB5/PC13/PD2/PE5 同翻）| 结构体映射寄存器、时钟门控、"先清后写" |
| `Makefile` | 编译/链接/反汇编 | `-nostartfiles -nostdlib`（自给自足）|

## 编译与烧录

```bash
make                                    # 产物 build/blink.elf/.bin（568 字节）
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
        -c "program build/blink.elf verify reset exit"
```

## 上板验证

红绿 LED **同步**闪烁（扫描版同时翻转 5 个候选脚）。
**当时正是靠它锁定了 LED0=PB5 红 / LED1=PE5 绿**——板载 LED 未知时的引脚侦察手段。

## 知识点闭环

上电两步约定 → 向量表 → Reset_Handler 搭 C 环境（.data 拷贝/.bss 清零）→ `bl main`。
逐行解读见 `docs/day01-notes.md` §3（含启动流程图、内存地图、VMA/LMA 图解）。

## 思考题（答案在 day01-notes §7）

1. 向量表[0] 为什么存"值"而不是"地址"？
2. 删掉清 .bss 循环，程序什么时候才爆？
3. `bl main` 后的 `b .` 不写会怎样？

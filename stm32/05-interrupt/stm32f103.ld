/* =====================================================================
 * stm32f103.ld — 链接脚本（第 1 课）
 *
 * 链接脚本回答两个问题：
 *   1. 这块芯片的内存地图长什么样？（MEMORY 命令）
 *   2. 代码 / 数据的各个段分别放到哪里？（SECTIONS 命令）
 *
 * STM32F103ZET6（高密度）：512KB Flash @ 0x08000000，64KB SRAM @ 0x20000000
 * ===================================================================== */

/* 程序入口。ENTRY 只写进 ELF 头（调试器 / objdump 用），
 * 真正的入口是硬件读向量表 —— 但让两者一致是好习惯 */
ENTRY(Reset_Handler)

MEMORY
{
    /* 名字 (属性) : ORIGIN = 起始地址, LENGTH = 大小
     * r=可读 w=可写 x=可执行 */
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}

/* 栈顶 = RAM 的最高地址。Cortex-M 的栈从高地址向低生长，
 * 所以"暂时没被用"的 RAM 顶端正好拿来当栈。
 * 向量表第 0 项放的就是这个值。 */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* ---- 向量表：必须是 flash 的第一个内容（硬件约定）---- */
    .isr_vector :
    {
        KEEP(*(.isr_vector))   /* KEEP：即使没有任何人引用，也不许被链接器
                                  的垃圾回收（--gc-sections）删掉 */
    } > FLASH

    /* ---- 代码 + 常量：放 flash ---- */
    .text :
    {
        *(.text*)              /* 所有目标文件的代码段 */
        *(.rodata*)            /* const 常量、字符串字面量 */
        . = ALIGN(4);
    } > FLASH

    /* ---- 已初始化数据：运行在 RAM，初值存在 flash ----
     * "> RAM AT> FLASH" 的意思是：一份数据，两个地址
     *   VMA（运行地址）= RAM   —— 代码里访问 x 时实际读写的地址
     *   LMA（存储地址）= flash —— 初值 42 烧在 flash 里的位置
     * 正因为有 LMA/VMA 之分，复位后才需要"把初值从 flash 搬到 RAM"：
     *   _sidata        = 这段在 flash 里的地址（LMA），给启动代码当源地址
     *   _sdata ~ _edata= 这段在 RAM 里的位置（VMA），当目的地址 */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;            /* . 表示"当前位置指针"（分配游标）*/
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH

    /* _sidata = .data 段的 LMA（初值在 flash 中的存放地址）
     * 启动代码拿它当"拷初值"的源地址：
     *   flash 里的 _sidata ──拷贝──> RAM 里的 _sdata */
    _sidata = LOADADDR(.data);

    /* ---- 未初始化 / 零初始化数据：只占 RAM ----
     * NOLOAD：烧录时不给它占 flash 空间，启动时由代码清零即可 */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)              /* 多个文件都声明过的未初始化全局变量 */
        . = ALIGN(4);
        _ebss = .;
        _end = .;              /* 堆的起点（以后自己写 malloc 时用）*/
    } > RAM

    /* ---- 丢弃：嵌入式用不到的东西 ---- */
    /DISCARD/ :
    {
        *(.ARM.exidx*)         /* C++ 异常展开表 */
        *(.comment)
    }
}

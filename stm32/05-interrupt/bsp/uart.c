/* =====================================================================
 * uart.c — USART1 驱动实现（第 4 课）
 *
 * 串口帧格式（115200-8-N-1）：空闲高电平，起始位低，8 数据位 LSB 先行，
 * 无校验，1 停止位高。每字节 10 位 → 115200/10 = 11520 字节/秒。
 *
 * 波特率公式（RM0008 USART 章）：
 *   波特率 = fCK / (16 × USARTDIV)      USARTDIV 是 12.4 位定点数
 *   BRR 寄存器值 = USARTDIV × 16 = fCK / 波特率
 *   例：72MHz / 115200 = 625 = 0x271（mantissa=39, fraction=1）
 * ===================================================================== */
#include "uart.h"
#include "gpio.h"
#include "board.h"
#include "stm32f103.h"
#include <stdarg.h>

void uart1_init(uint32_t baud)
{
    /* 1. 开时钟：USART1 在 APB2（72MHz），PA9/PA10 也在这条总线上 */
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN;

    /* 2. 引脚：PA9=TX 复用推挽（数据方向由 USART 硬件接管），
     *          PA10=RX 浮空输入（电平完全由对方驱动） */
    gpio_init(GPIOA, 9,  GPIO_MODE_AF_PP_2M);
    gpio_init(GPIOA, 10, GPIO_MODE_INPUT_FLOAT);

    /* 3. 波特率：BRR = fCK / 波特率（72M/115200 = 625）
     *    四舍五入让误差最小；BRR 的 12.4 编码恰好等于这个值 */
    USART1->BRR = ((72000000UL + baud / 2) / baud);   /* 四舍五入取整 */

    /* 4. 使能：总开关 UE + 发送 TE + 接收 RE */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void uart_putc(char c)
{
    /* \n 在串口世界里要配对成 \r\n（Windows 风格行尾，终端才换行）*/
    if (c == '\n') {
        uart_putc('\r');
    }
    /* 等 TXE：发送数据寄存器空了才能写下一个字节。
     * 轮询版简单可靠；第 5 课学完中断会知道 DMA/中断版怎么省 CPU。 */
    while (!(USART1->SR & USART_SR_TXE)) {
        /* 自旋等待 */
    }
    USART1->DR = (uint32_t)c;
}

char uart_getc(void)
{
    /* 等 RXNE：收到一个字节。读 DR 自动清除 RXNE。 */
    while (!(USART1->SR & USART_SR_RXNE)) {
        /* 自旋等待 */
    }
    return (char)(USART1->DR & 0xFF);
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

/* ---- 迷你 printf：不依赖任何 C 库（-nostdlib 下也没法依赖）----
 * 支持：%d 有符号十进制  %u 无符号  %x 十六进制  %c 字符  %s 字符串  %%
 * 数字转字符串的套路：从低位到高位逐位剥出来（除基取余），再倒序打印 */
static void print_unsigned(unsigned v, unsigned base)
{
    char buf[12];                       /* 32 位十进制最多 10 位，留余量 */
    uint32_t i = 0;
    do {
        uint32_t d = v % base;
        buf[i++] = (d < 10) ? (char)('0' + d) : (char)('a' + d - 10);
        v /= base;
    } while (v);
    while (i--) {                       /* 倒序输出 = 从高位到低位 */
        uart_putc(buf[i]);
    }
}

void uart_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            uart_putc(*fmt);
            continue;
        }
        fmt++;                          /* 跳过 '%'，看下一个字符 */
        switch (*fmt) {
        case 'd': {
            int v = va_arg(ap, int);
            if (v < 0) {                /* 负数：先打负号再按绝对值打 */
                uart_putc('-');
                v = -v;
            }
            print_unsigned((unsigned)v, 10);
            break;
        }
        case 'u': print_unsigned(va_arg(ap, unsigned), 10); break;
        case 'x': print_unsigned(va_arg(ap, unsigned), 16); break;
        case 'c': uart_putc((char)va_arg(ap, int));         break;
        case 's': uart_puts(va_arg(ap, const char *));      break;
        case '%': uart_putc('%');                           break;
        default:  break;                    /* 不认识的格式符：忽略 */
        }
    }
    va_end(ap);
}

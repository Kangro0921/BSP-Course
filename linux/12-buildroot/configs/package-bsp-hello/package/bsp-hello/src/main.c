/* ============================================================
 * bsp-hello 应用的 main.c —— 第 12 课 Buildroot 包的源码部分
 * 编进 rootfs 后在板子/QEMU 里跑：/usr/bin/bsp-hello
 * 这就是你阶段一 main.c 的"发行版形态"：
 *   代码还是那段代码，交付方式从"烧录固件"变成了"系统里的一个程序"
 * ============================================================ */
#include <stdio.h>

int main(void)
{
    printf("Hello from a Buildroot package!\n");
    printf("这条消息穿过：源码 -> Buildroot 配方 -> rootfs -> init -> shell -> 你\n");
    return 0;
}

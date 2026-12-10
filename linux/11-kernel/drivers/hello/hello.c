// ============================================================
// hello.c — 第一个内核模块（第 11 课热身）
// 对应阶段一的 main.c —— 但这次 "main" 是被内核调用的
// 编译环境：WSL2（本机内核头文件即可，无需板子）
// ============================================================
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>

static int __init hello_init(void)
{
    /* printk 类似 printf，但走内核日志缓冲；
     * KERN_INFO 是日志级别（数字越小越严重）。
     * 用 insmod 加载时此刻被调用——模块世界的 "main" */
    pr_info("Hello, BSP course! I am a kernel module.\n");
    pr_info("   (阶段一的你写过裸机 main；现在你是内核的客人)\n");
    return 0;    /* 非 0 = init 失败，模块不会加载 */
}

static void __exit hello_exit(void)
{
    /* rmmod 时调用。与 init 严格配对，所有资源在此归还 */
    pr_info("Goodbye, kernel.\n");
}

module_init(hello_init);      /* 注册加载入口 */
module_exit(hello_exit);      /* 注册卸载入口 */

MODULE_LICENSE("GPL");        /* 内核坚持 GPL，不写会污染内核符号警告 */
MODULE_AUTHOR("BSP Course");
MODULE_DESCRIPTION("Lesson 11: hello module");

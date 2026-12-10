// ============================================================
// dt_hello.c — 设备树驱动的"钥匙开锁"实验（第 11 课核心）
//
// 配对：10-device-tree/dts/my-leds.dts 里的节点
//   bsp-hello@0 { compatible = "bspcourse,hello";
//                 message = "hello from device tree!"; count = <42>; };
//
// 原理：platform 总线在启动时扫描设备树，节点里每个 compatible
// 字符串去驱动总线里"挂号"的驱动逐个匹配——中了就调 probe。
// 这正是"board.h 编译期绑定"被设备树"运行期绑定"取代的现场。
// ============================================================
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/string.h>

static int dt_hello_probe(struct platform_device *pdev)
{
    /* probe = "驱动和设备见面会"。pdev 就是被匹配上的那个节点 */
    const char *msg = NULL;
    u32 count = 0;

    /* 从设备树节点读属性——这是"board.h 宏"的运行期形态 */
    of_property_read_string(pdev->dev.of_node, "message", &msg);
    of_property_read_u32(pdev->dev.of_node, "count", &count);

    pr_info("dt-hello: probe! compatible matched!\n");
    pr_info("dt-hello: message = %s\n", msg ? msg : "(missing)");
    pr_info("dt-hello: count   = %u  (期待 42 —— 钥匙开锁成功)\n", count);
    return 0;
}

static int dt_hello_remove(struct platform_device *pdev)
{
    pr_info("dt-hello: remove\n");
    return 0;
}

/* of_match_table：驱动亮出自己的"钥匙串"，总线拿它逐个试设备树节点 */
static const struct of_device_id dt_hello_of_match[] = {
    { .compatible = "bspcourse,hello" },   /* ← 和 dts 里一字不差！*/
    { /* 结尾哨兵必须留空 */ }
};
MODULE_DEVICE_TABLE(of, dt_hello_of_match);

static struct platform_driver dt_hello_driver = {
    .probe  = dt_hello_probe,
    .remove = dt_hello_remove,
    .driver = {
        .name           = "dt-hello",
        .of_match_table = dt_hello_of_match,
    },
};

module_platform_driver(dt_hello_driver);    /* 一行搞定 init/exit 注册 */

MODULE_LICENSE("GPL");
MODULE_AUTHOR("BSP Course");

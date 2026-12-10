// ============================================================
// dt_led.c — 设备树 LED 驱动（第 11 课终极练习）
// 配对：10-device-tree/dts/my-leds.dts 的 leds 节点
//
// 对照阶段一 bsp/led.c —— 观察什么"消失"了：
//   ✗ RCC->APB2ENR 时钟门控   → gpiod 子系统自动管理
//   ✗ CRL/CRH 先清后写        → gpiod_set_value 内部处理
//   ✗ #if LED0_ACTIVE_LOW     → 极性进设备树 GPIO_ACTIVE_LOW，代码零判断
//   ✗ BSRR 原子性焦虑         → 内核 API 线程安全
// 你的 led.c 30 行实现，在这里缩成"注册 + 两个回调"
// ——知识没消失，是被分层吸收进了设备树与子系统（第 7 课思想的工业级版）
// ============================================================
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/leds.h>
#include <linux/gpio/consumer.h>

struct bsp_led {
    struct led_classdev cdev;        /* 内核 LED 类设备（sysfs 自动生成）*/
    struct gpio_desc  *gpiod;        /* 从设备树拿到的引脚句柄           */
};

/* sysfs 里 echo 1/0 > brightness 时内核回调这里 */
static void bsp_led_brightness_set(struct led_classdev *cdev,
                                    enum led_brightness b)
{
    struct bsp_led *led = container_of(cdev, struct bsp_led, cdev);
    /* gpiod_set_value 自动处理"设备树声明的低电平点亮"——
     * 逻辑值(1=亮) 翻译成物理电平由子系统完成 */
    gpiod_set_value(led->gpiod, b ? 1 : 0);
}

static int bsp_led_probe(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct bsp_led *led;
    struct gpio_desc *gpiod;
    int ret;

    /* 从设备树节点取第一个 gpios 属性 —— "name 加索引"是设备树惯例 */
    gpiod = devm_gpiod_get(dev, NULL, GPIOD_OUT_LOW);
    if (IS_ERR(gpiod))
        return PTR_ERR(gpiod);      /* 失败返回错误码，probe 失败=不绑定 */

    led = devm_kzalloc(dev, sizeof(*led), GFP_KERNEL);
    led->gpiod = gpiod;
    led->cdev.name = dev_name(dev);           /* 用节点名当 LED 名      */
    led->cdev.brightness_set = bsp_led_brightness_set;
    led->cdev.max_brightness = 1;

    /* 注册进内核 led 类 → /sys/class/leds/<name>/brightness 自动出现 */
    ret = devm_led_classdev_register(dev, &led->cdev);
    if (ret)
        return ret;

    dev_info(dev, "registered (对照阶段一：led_init 的 30 行成了 20 行)\n");
    return 0;
}

static const struct of_device_id bsp_led_of_match[] = {
    { .compatible = "bspcourse,gpio-led" },   /* 注意：与 dts 保持一字不差 */
    { }
};
MODULE_DEVICE_TABLE(of, bsp_led_of_match);

static struct platform_driver bsp_led_driver = {
    .probe  = bsp_led_probe,
    .driver = {
        .name           = "bsp-led",
        .of_match_table = bsp_led_of_match,
    },
};

module_platform_driver(bsp_led_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("BSP Course");

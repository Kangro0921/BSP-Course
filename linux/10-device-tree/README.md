# 10-device-tree — 设备树：board.h 的终极形态

> 一句话：设备树 = 把 board.h 从"编译期 #define"升级为
> "运行期数据文件"——同一份内核，配不同 .dtb 就能跑不同板。

## 学习目标

1. 掌握 DTS 语法三件套：节点 / 属性 / label&引用
2. 理解匹配机制：驱动 `compatible` 字符串 ↔ 设备树节点
3. 会用 dtc（编译）、反编译（dtb→dts）、在 /proc/device-tree 里"看到"它
4. 亲手写一个 LED 节点，为第 11 课的驱动对接做准备

## 语法速成（对照 board.h 学，10 分钟上手）

```dts
 /* board.h 写法:                          设备树写法: */
 /* #define LED0_PORT GPIOB                */
 /* #define LED0_PIN  5                     */
 / {
     leds {                                   /* 节点 = 一个设备           */
         compatible = "gpio-leds";            /* 属性 = 驱动匹配的钥匙      */
         led0 {
             label = "red";
             gpios = <&gpiob 5 GPIO_ACTIVE_LOW>;  /* &label 引用其他节点  */
         };
         led1 { gpios = <&gpioe 5 GPIO_ACTIVE_LOW>; };
     };
 };
```

**思想转变**：阶段一换板要改 board.h + 重编译 BSP；设备树世界换板只换 .dtb，内核镜像不动。

## 分步操作

```bash
# 1. 工具热身：反编译一个现成 dtb 看看真身
./scripts/decompile-demo.sh
#    → 把 vexpress 的 dtb 反编译成 dts，肉眼读"官方怎么写"

# 2. 编译我们自己写的示例
dtc -I dts -O dtb -o my-leds.dtb dts/my-leds.dts

# 3. 反编译回来对照（源码→二进制→源码无损往返）
dtc -I dtb -O dts -o /dev/stdout my-leds.dtb

# 4. 在运行的 Linux 里"看到"设备树（第 8 课 run.sh 起的系统内）
ls /proc/device-tree/
cat /proc/device-tree/model
#    ——设备树不是文件！是内核启动时解析后展现在 proc 里的活数据
```

## DTS 核心语法卡片

| 语法 | 含义 | 阶段一对应 |
|---|---|---|
| `节点 { }` | 一个设备 | 一个外设实例 |
| `compatible = "x,y"` | 驱动匹配钥匙 | 无（编译期绑定的替代品）|
| `reg = <addr size>` | 寄存器地址 | `#define GPIOB_BASE ...` |
| `interrupts = <...>` | 中断号+触发方式 | 向量表 IRQ 号 |
| `clocks = <&clkin>` | 时钟引用 | `RCC->APB2ENR` 位 |
| `&label` | 跨节点引用 | 头文件 include |
| `phandle` | 引用的数字锚点 | 指针的设备树版 |

## 真板分支（i.MX6ULL）

改 `arch/arm/dts/imx6ull-14x14-evk.dts` 加自己的 LED 节点 → 编 dtb → 内核启动日志看 `leds_gpio` probe 是否成功。

## 思考题

1. compatible 为什么要写 `"厂商,设备"` 两段式？（生态复用：同 IP 不同厂）
2. 没有 drivers 的参与，.dtb 单独存在有意义吗？（纯数据，钥匙要有锁才有用）
3. `/proc/device-tree` 里的文件大小 = 属性值大小——试着用 `wc -c` 验证一个 `gpios` 属性是 8 字节（phandle+gpio+flag 各 4 字节）

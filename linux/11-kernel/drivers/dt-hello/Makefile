# dt-hello 模块：用法同 hello，但需要板子上（QEMU 内核里）加载
# 并配合第 10 课的 my-leds.dtb（含 bsp-hello 节点）
KDIR ?= /lib/modules/$(shell uname -r)/build

obj-m += dt_hello.o

all:
	make -C $(KDIR) M=$(CURDIR) modules
clean:
	make -C $(KDIR) M=$(CURDIR) clean

# ============================================================
# 第 11 课 hello 模块的 Makefile
# 用法（WSL 内）：
#   make KDIR=/lib/modules/$(uname -r)/build   # 编
#   sudo insmod hello.ko; dmesg | tail        # 装与看
#   sudo rmmod hello                           # 卸
#   make clean
# ============================================================
KDIR ?= /lib/modules/$(shell uname -r)/build

obj-m += hello.o

all:
	make -C $(KDIR) M=$(CURDIR) modules
clean:
	make -C $(KDIR) M=$(CURDIR) clean

KDIR ?= /lib/modules/$(shell uname -r)/build

obj-m += dt_led.o

all:
	make -C $(KDIR) M=$(CURDIR) modules
clean:
	make -C $(KDIR) M=$(CURDIR) clean

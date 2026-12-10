# ============================================================
# 第 2 课 Makefile — 与第 1 课的差异：
#   1. SRCS_C 多了 bsp/gpio.c 和 bsp/led.c（多文件工程）
#   2. CFLAGS 加了 -Ibsp（main.c 里 #include "led.h" 能找到）
# ============================================================

TARGET  := blink
BUILD   := build

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

CPUFLAGS := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPUFLAGS) -std=c99 -O2 -g -Wall -Wextra -Ibsp \
            -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables
LDFLAGS  := $(CPUFLAGS) -nostartfiles -nostdlib \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
            -T stm32f103.ld

SRCS_ASM := startup_stm32f103.s
SRCS_C   := main.c bsp/gpio.c bsp/led.c bsp/rcc.c bsp/uart.c bsp/exti.c bsp/systick.c
VPATH    := bsp          # 让模式规则能在 bsp/ 里找到 gpio.c/led.c
OBJS     := $(addprefix $(BUILD)/,$(SRCS_ASM:.s=.o) $(notdir $(SRCS_C:.c=.o)))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.s | $(BUILD)
	$(CC) $(CPUFLAGS) -x assembler-with-cpp -c $< -o $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

disasm: $(BUILD)/$(TARGET).elf
	$(OBJDUMP) -d $(BUILD)/$(TARGET).elf > $(BUILD)/$(TARGET).lst

$(BUILD):
	-mkdir $(BUILD)

clean:
	-rm -rf $(BUILD)
	-rmdir /s /q $(BUILD)

.PHONY: all disasm clean

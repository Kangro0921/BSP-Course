# ============================================================
# STM32F103 裸机 BSP 第 1 课 — Makefile
# 用法： make        编译
#       make disasm  生成反汇编清单（看 Reset_Handler 的机器码）
#       make clean   清理
# ============================================================

TARGET  := blink
BUILD   := build

# 换工具链路径时只需改这里，例如：
#   make CROSS=/c/Arm/ARMGNUToolchain/bin/arm-none-eabi-
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

CPUFLAGS := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPUFLAGS) -std=c99 -O2 -g -Wall -Wextra \
            -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables
LDFLAGS  := $(CPUFLAGS) -nostartfiles -nostdlib \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
            -T stm32f103.ld

SRCS_ASM := startup_stm32f103.s
SRCS_C   := main.c
OBJS     := $(addprefix $(BUILD)/,$(SRCS_ASM:.s=.o) $(SRCS_C:.c=.o))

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

# "-" 前缀 = 出错也不中断（兼容 cmd 和 MSYS 两种 shell）
$(BUILD):
	-mkdir $(BUILD)

clean:
	-rm -rf $(BUILD)
	-rmdir /s /q $(BUILD)

.PHONY: all disasm clean

PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
LD = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy # converts .elf to .bin
SIZE = $(PREFIX)size 	   # prints table with sizes 


TARGET = astra
BUILD = build
ifeq ($(MAKECMDGOALS),qemu)
BUILD = build/qemu
endif

SOURCE := $(BUILD)/.source
ifeq ($(origin SRC),undefined)
	ifneq ($(wildcard $(SOURCE)),)
		SRC := $(shell cat $(SOURCE))
	else 
		SRC := app/main.c
	endif
endif

C_SOURCES = kernel/port/system_init.c $(wildcard drivers/src/*.c) $(wildcard kernel/src/*.c) $(wildcard drivers/devices/src/*.c)
AS_SOURCES = kernel/port/startup_stm32f429zi.s 

PYTHON ?= python3
LDSCRIPT = link/stm32f429zi.ld 

MCU = -mcpu=cortex-m4 -mthumb -mfloat-abi=soft

CFLAGS  = $(MCU) -Wall -Wextra -Og -g -ffreestanding -nostdlib
CFLAGS += -I drivers/include -I kernel/port -Ikernel/include -Idrivers/devices/include
ASFLAGS = $(MCU) -Wall
LDFLAGS = $(MCU) -T$(LDSCRIPT) -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

C_OBJECTS = $(addprefix $(BUILD)/, $(C_SOURCES:.c=.o))		# replace main.c with main.o	
C_OBJECTS += $(addprefix $(BUILD)/, $(SRC:.c=.o))
AS_OBJECTS = $(addprefix $(BUILD)/, $(AS_SOURCES:.s=.o))	# creates startup_stm32f429zi.o

OBJECTS = $(C_OBJECTS) $(AS_OBJECTS)

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin size 

CONFIG_FILE = astra.config
CONFIG_SCRIPT = scripts/config/gen_conf.py
CONFIG_HEADER = kernel/include/os_config.h

$(CONFIG_HEADER): $(CONFIG_FILE) $(CONFIG_SCRIPT)
	cd scripts/config && $(PYTHON) gen_conf.py

$(C_OBJECTS): $(CONFIG_HEADER)

# create .elf file
$(BUILD)/$(TARGET).elf: $(OBJECTS)
	@mkdir -p $(BUILD)
	@echo "$(SRC)" > $(SOURCE)
	$(LD) $(LDFLAGS) -o $@ $^

# create .bin file (strip meta data)
$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# compile source code to machine code	
$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -c $< -o $@

# utilities
size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

flash: $(BUILD)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $< verify reset exit"

qemu: CFLAGS += -DSIM_QEMU
qemu: LDSCRIPT = link/qemu_stm32f429zi.ld
qemu: $(BUILD)/$(TARGET).elf
	qemu-system-arm -M netduinoplus2 -cpu cortex-m4 -display none -serial null -serial mon:stdio -kernel $<

renode: $(BUILD)/$(TARGET).elf
	renode --console -e "start @renode/stm32f429zi_disc1.resc"
renode_ui: $(BUILD)/$(TARGET).elf
	renode --ui -e "start @renode/stm32f429zi_disc1.resc"

clean:
	rm -rf $(BUILD)

.PHONY: all clean flash size qemu renode renode_ui

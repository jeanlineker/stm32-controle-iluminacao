# =====================================================================
#  Firmware — Controle Automático de Iluminação (STM32F103C8T6)
#  Toolchain livre: arm-none-eabi-gcc + make + OpenOCD + GDB
# =====================================================================
#  make              compila (build/firmware.elf/.bin/.hex/.map)
#  make size         uso de Flash e RAM
#  make flash        grava e verifica via ST-Link (OpenOCD)
#  make debug-server sobe o OpenOCD (porta GDB 3333)
#  make gdb          abre o GDB já conectado, com o script gdb/sessao.gdb
#  make test         testes unitários da lógica no PC (gcc nativo)
#  make clean        apaga build/
#
#  Alternativa sem o GCC da ARM: make TOOLCHAIN=llvm (clang + ld.lld)
# =====================================================================

PROJETO   := firmware
BUILD     := build
TOOLCHAIN ?= gcc

ifeq ($(TOOLCHAIN),llvm)
  CC      := clang --target=thumbv7m-none-eabi
  LD_CMD  := ld.lld
  OBJCOPY := llvm-objcopy
  SIZE    := llvm-size
else
  PREFIXO ?= arm-none-eabi-
  CC      := $(PREFIXO)gcc
  OBJCOPY := $(PREFIXO)objcopy
  SIZE    := $(PREFIXO)size
endif
GDB      ?= gdb-multiarch
OPENOCD  ?= openocd
HOSTCC   ?= gcc

FONTES := startup/startup_stm32f103.c \
          drivers/clock.c drivers/systick.c drivers/gpio.c \
          drivers/i2c.c drivers/bh1750.c drivers/tim.c \
          src/debounce.c src/controle.c src/app.c src/main.c

INCLUDES := -Iinclude -Idrivers -Isrc

CPU    := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
CFLAGS := $(CPU) -std=c11 -O1 -g3 -Wall -Wextra -Wshadow -Wconversion \
          -Wno-sign-conversion -ffreestanding -fno-common \
          -ffunction-sections -fdata-sections -MMD -MP $(INCLUDES)

LDSCRIPT := stm32f103c8.ld
ifeq ($(TOOLCHAIN),llvm)
  LDFLAGS := -T $(LDSCRIPT) --gc-sections -Map=$(BUILD)/$(PROJETO).map
else
  LDFLAGS := $(CPU) -T $(LDSCRIPT) -nostdlib -nostartfiles \
             -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(PROJETO).map -lgcc
endif

OBJETOS := $(addprefix $(BUILD)/,$(FONTES:.c=.o))

OPENOCD_CFG := -f openocd.cfg

.PHONY: all size flash debug-server gdb test clean

all: $(BUILD)/$(PROJETO).elf $(BUILD)/$(PROJETO).bin $(BUILD)/$(PROJETO).hex size

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(PROJETO).elf: $(OBJETOS) $(LDSCRIPT)
ifeq ($(TOOLCHAIN),llvm)
	$(LD_CMD) $(LDFLAGS) $(OBJETOS) -o $@
else
	$(CC) $(OBJETOS) $(LDFLAGS) -o $@
endif

$(BUILD)/$(PROJETO).bin: $(BUILD)/$(PROJETO).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(PROJETO).hex: $(BUILD)/$(PROJETO).elf
	$(OBJCOPY) -O ihex $< $@

size: $(BUILD)/$(PROJETO).elf
	$(SIZE) $<

flash: $(BUILD)/$(PROJETO).elf
	$(OPENOCD) $(OPENOCD_CFG) -c "program $< verify reset exit"

debug-server:
	$(OPENOCD) $(OPENOCD_CFG)

gdb: $(BUILD)/$(PROJETO).elf
	$(GDB) -x gdb/sessao.gdb $<

# Testes da lógica pura (controle, debounce, conversão do BH1750) no PC.
test:
	@mkdir -p $(BUILD)/test
	$(HOSTCC) -std=c11 -Wall -Wextra -Werror $(INCLUDES) \
	    test/testes.c src/controle.c src/debounce.c -o $(BUILD)/test/testes
	./$(BUILD)/test/testes

clean:
	rm -rf $(BUILD)

-include $(OBJETOS:.o=.d)

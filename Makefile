# ===================================================================
# Complete ESP8266 NonOS SDK Project Makefile
# ===================================================================

TARGET = heatbed
-include Makefile.local
SDK_BASE ?= $(HOME)/ESP8266_NONOS_SDK
ESPPORT ?= COM5
ESPBAUD ?= 921600
FLASH_SIZE_MAP ?= 6
FLASH_SIZE ?= 4MB-c1
PYTHON ?= python3

ifneq ($(FLASH_SIZE_MAP),6)
$(error This project uses the 4MB 1MB+1MB SPI_FLASH_SIZE_MAP; update the partition table before changing it)
endif

XTENSA ?= xtensa-lx106-elf-
CC = $(XTENSA)gcc
LD = $(XTENSA)gcc
OBJCOPY = $(XTENSA)objcopy

CFLAGS = -mlongcalls -mtext-section-literals -Os -Wall -Werror \
	-Wno-unused-function -Wno-unused-variable -DICACHE_FLASH
INCLUDES = -I$(SDK_BASE)/include -I$(SDK_BASE)/include/json -I$(SRC_DIR)
LD_SCRIPT = $(SDK_BASE)/ld/eagle.app.v6.new.2048.ld

LDFLAGS = -nostdlib -mlongcalls -mtext-section-literals -Wl,-EL \
	-Wl,--no-check-sections -Wl,--gc-sections -Wl,-u,call_user_start1 \
	-Wl,-static -T$(LD_SCRIPT) -L$(SDK_BASE)/lib \
	-Wl,--start-group -lc -lm -lgcc -lpwm -lhal -lphy -lpp -lnet80211 -llwip \
	-lwpa -lcrypto -lmain -ldriver -Wl,--end-group

SRC_DIR = user
BUILD_DIR = build
BIN_DIR = bin
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
APP_BIN = $(BIN_DIR)/$(TARGET).bin

.PHONY: all clean flash erase_flash

all: $(APP_BIN)

$(APP_BIN): $(TARGET).out tools/gen_appbin_compat.py $(SDK_BASE)/tools/gen_appbin.py
	@mkdir -p $(BUILD_DIR) $(BIN_DIR)
	cd $(BUILD_DIR) && \
		$(OBJCOPY) --only-section .text -O binary ../$(TARGET).out eagle.app.v6.text.bin && \
		$(OBJCOPY) --only-section .data -O binary ../$(TARGET).out eagle.app.v6.data.bin && \
		$(OBJCOPY) --only-section .rodata -O binary ../$(TARGET).out eagle.app.v6.rodata.bin && \
		$(OBJCOPY) --only-section .irom0.text -O binary ../$(TARGET).out eagle.app.v6.irom0text.bin && \
		COMPILE=gcc $(PYTHON) ../tools/gen_appbin_compat.py \
			$(SDK_BASE)/tools/gen_appbin.py --toolchain-prefix "$(XTENSA)" \
			../$(TARGET).out 2 0 0 $(FLASH_SIZE_MAP) 1 && \
		cp eagle.app.flash.bin ../$(APP_BIN)

$(TARGET).out: $(OBJECTS) $(LD_SCRIPT)
	$(LD) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c user/user_config.h
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(TARGET).out

erase_flash:
	$(PYTHON) -m esptool --chip esp8266 --port $(ESPPORT) erase-flash

flash: all
	$(PYTHON) -m esptool --chip esp8266 --port $(ESPPORT) --baud $(ESPBAUD) \
		write-flash --flash-mode qio --flash-freq 40m --flash-size $(FLASH_SIZE) \
		0x00000 $(SDK_BASE)/bin/boot_v1.7.bin \
		0x001000 $(APP_BIN) \
		0x0FE000 $(SDK_BASE)/bin/blank.bin \
		0x3FC000 $(SDK_BASE)/bin/esp_init_data_default_v08.bin \
		0x3FE000 $(SDK_BASE)/bin/blank.bin

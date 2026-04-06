PROJECT := stm32_usb_cdc_hid_template

# Supported DEVICE values:
# - stm32f103c8t6
# - stm32f401ccu6
# - stm32f411ceu6
DEVICE ?= stm32f103c8t6
LIBOPENCM3_DIR ?= libopencm3

FW_SRC := src/main.c \
          src/app.c \
          src/core/event_queue.c \
          src/drivers/uart_ring.c \
          src/drivers/ps2.c \
          src/services/svc_bridge_uart_cdc.c \
          src/services/svc_ps2_to_hid.c \
          src/usb_composite.c
FW_OBJ := $(FW_SRC:.c=.o)

HOST_CC ?= gcc
HOST_CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude

# -------- Host tests --------
test_event_queue: tests/test_event_queue.c src/core/event_queue.c
	$(HOST_CC) $(HOST_CFLAGS) $^ -o $@

test_bridge: tests/test_bridge.c src/services/svc_bridge_uart_cdc.c
	$(HOST_CC) $(HOST_CFLAGS) $^ -o $@

test_ps2_to_hid: tests/test_ps2_to_hid.c src/services/svc_ps2_to_hid.c src/drivers/ps2.c src/core/event_queue.c
	$(HOST_CC) $(HOST_CFLAGS) $^ -o $@

test: test_event_queue test_bridge test_ps2_to_hid
	./test_event_queue
	./test_bridge
	./test_ps2_to_hid

clean:
	$(RM) $(FW_OBJ) $(PROJECT).elf $(PROJECT).bin $(PROJECT).hex
	$(RM) test_event_queue test_bridge test_ps2_to_hid

.PHONY: all clean test

# -------- Firmware build (requires libopencm3) --------
ifeq ($(findstring stm32f103,$(DEVICE)),stm32f103)
  MCU_FAMILY := stm32f1
  CFLAGS += -DSTM32F1 -DSTM32F103
else ifneq ($(filter stm32f401% stm32f411%,$(DEVICE)),)
  MCU_FAMILY := stm32f4
  CFLAGS += -DSTM32F4
  ifneq ($(findstring stm32f411,$(DEVICE)),)
    CFLAGS += -DSTM32F411
  endif
else
$(error Unsupported DEVICE='$(DEVICE)')
endif

OPENCM3_LIB := opencm3_$(MCU_FAMILY)

CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes
CFLAGS += -ffunction-sections -fdata-sections -Os -g3 -Iinclude -I$(LIBOPENCM3_DIR)/include
LDFLAGS += -Wl,--gc-sections
LDLIBS += -L$(LIBOPENCM3_DIR)/lib -l$(OPENCM3_LIB)

ifneq ($(filter test test_event_queue test_bridge test_ps2_to_hid clean,$(MAKECMDGOALS)),)
# skip libopencm3 includes for host-only goals
else
include $(LIBOPENCM3_DIR)/mk/genlink-config.mk
include $(LIBOPENCM3_DIR)/mk/gcc-config.mk
include $(LIBOPENCM3_DIR)/mk/genlink-rules.mk

all: $(PROJECT).elf $(PROJECT).bin $(PROJECT).hex

$(PROJECT).elf: $(FW_OBJ) $(LDSCRIPT)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(ARCH_FLAGS) $(FW_OBJ) $(LDFLAGS) $(ARCH_FLAGS) -T$(LDSCRIPT) $(LDLIBS) -o $@
	$(SIZE) $@

$(PROJECT).bin: $(PROJECT).elf
	$(OBJCOPY) -Obinary $< $@

$(PROJECT).hex: $(PROJECT).elf
	$(OBJCOPY) -Oihex $< $@
endif

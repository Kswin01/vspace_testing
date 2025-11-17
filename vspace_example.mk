#
# Copyright 2025, UNSW
#
# SPDX-License-Identifier: BSD-2-Clause
#

# QEMU := qemu-system-aarch64
DTC := dtc
PYTHON ?= python3

METAPROGRAM := $(TOP)/meta.py

MICROKIT_TOOL ?= $(MICROKIT_SDK)/bin/microkit
DEBUGGER:=${TOP}/apps/debugger
LWIP:=$(SDDF)/network/ipstacks/lwip/src
BENCHMARK:=$(SDDF)/benchmark
UTIL:=$(SDDF)/util
ETHERNET_DRIVER:=$(SDDF)/drivers/network/$(DRIV_DIR)
SERIAL_COMPONENTS := $(SDDF)/serial/components
SERIAL_DRIVER := $(SDDF)/drivers/serial/$(SERIAL_DRIV_DIR)
TIMER_DRIVER:=$(SDDF)/drivers/timer/$(TIMER_DRV_DIR)
NETWORK_COMPONENTS:=$(SDDF)/network/components
DEBUGGER_INCLUDE:=$(TOP)/net_debugger/include

BOARD := $(MICROKIT_BOARD)
BOARD_DIR := $(MICROKIT_SDK)/board/$(MICROKIT_BOARD)/$(MICROKIT_CONFIG)
IMAGE_FILE := loader.img
REPORT_FILE := report.txt
SYSTEM_FILE := vspace_example.system
DTS := $(SDDF)/dts/$(MICROKIT_BOARD).dts
DTB := $(MICROKIT_BOARD).dtb
METAPROGRAM := $(TOP)/meta.py

vpath %.c ${TOP_LEVEL}

# The base images for this example
IMAGES := parent.elf child.elf

include $(LIONSOS)/lib/libc/libc.mk

CFLAGS := \
	-mtune=$(CPU) \
	-mstrict-align \
	-ffreestanding \
	-O2 \
	-g3 \
	-MD \
	-MP \
	-Wall \
	-Wno-unused-function \
	-Wno-bitwise-op-parentheses \
	-Wno-shift-op-parentheses \
	-I$(BOARD_DIR)/include \
	$(CFLAGS_ARCH) \
	-DBOARD_$(MICROKIT_BOARD) \
	-I$(LIONSOS)/include \
	-I$(SDDF)/include \
	-I$(SDDF)/include/microkit \
	-I$(SDDF)/libco \
	-I$(LIBGDB_DIR)/include \
	-I$(LIBGDB_DIR)/arch_include \
	-I$(LIONS_LIBC)/include \
	-I$(LIBVSPACE_DIR) \
  	-I${DEBUGGER_INCLUDE}/lwip \
	-I$(LWIP)/include \
	-I$(LWIP)/include/ipv4 \

LDFLAGS := -L$(BOARD_DIR)/lib -L$(LIONS_LIBC)/lib
LIBS :=  -lmicrokit -Tmicrokit.ld -lc libsddf_util_debug.a libvspace.a

CHECK_FLAGS_BOARD_MD5 := .board_cflags-$(shell echo -- ${CFLAGS} ${BOARD} ${MICROKIT_CONFIG} | shasum | sed 's/ *-//')

${CHECK_FLAGS_BOARD_MD5}:
	-rm -f .board_cflags-*
	touch $@

all: $(IMAGE_FILE)
$(IMAGES): $(LIONS_LIBC)/lib/libc.a libsddf_util_debug.a ${CHECK_FLAGS_BOARD_MD5} libvspace.a

%.elf: %.o
	$(LD) $(LDFLAGS) $< $(LIBS) -o $@

child.o: $(TOP)/child.c libsddf_util_debug.a
	$(CC) -c $(CFLAGS) $< -o $@

parent.o: $(TOP)/parent.c libsddf_util_debug.a
	$(CC) -c $(CFLAGS) $< -o $@

# $(DTB): $(DTS)
# 	dtc -q -I dts -O dtb $(DTS) > $(DTB)

$(SYSTEM_FILE): $(METAPROGRAM) $(IMAGES)
	$(PYTHON) $(METAPROGRAM) --output $(BUILD_DIR) --sdf $(SYSTEM_FILE)

${IMAGE_FILE} $(REPORT_FILE): $(IMAGES) $(SYSTEM_FILE)
	$(MICROKIT_TOOL) $(SYSTEM_FILE) --search-path $(BUILD_DIR) --board $(MICROKIT_BOARD) --config $(MICROKIT_CONFIG) -o $(IMAGE_FILE) -r $(REPORT_FILE)

SDDF_LIBC_INCLUDE := $(LIONS_LIBC)/include

include ${SDDF}/util/util.mk
include $(LIBVSPACE_DIR)/libvspace.mk

qemu: $(IMAGE_FILE)
	$(QEMU) $(QEMU_ARCH_ARGS) \
			-m size=2G \
			-nographic \
			-global virtio-mmio.force-legacy=false \
			-d guest_errors


clean::
	${RM} -f *.elf .depend* $
	find . -name \*.[do] |xargs --no-run-if-empty rm

clobber:: clean
	rm -f *.a
	rm -f ${IMAGE_FILE} ${REPORT_FILE}

-include $(DEPS)

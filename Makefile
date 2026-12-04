# Torus firmware build.
#
# Use build.sh or build.bat, or call make directly:
#   make [BOARD=<board>] [V=1] <target>
# "make help" lists the targets. The recipes need a POSIX shell; on Windows, build.bat provides one.

ifneq ($(shell echo "sh"),sh)
$(error This Makefile needs a POSIX shell. On Windows, build through build.bat)
endif

PROJECT := torus
BOARD   ?= nucleo_h743zi

# Images go to build/, object files below it
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj/$(BOARD)

CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy

MAKEFLAGS += --no-print-directory

# V=1 shows the full command lines
ifeq ($(V),1)
Q :=
else
Q := @
endif

# ---- Version: the VERSION file plus the git state ----

VERSION       := $(strip $(shell cat VERSION))
VERSION_PARTS := $(subst ., ,$(VERSION))

ifneq ($(words $(VERSION_PARTS)),3)
$(error VERSION must hold MAJOR.MINOR.PATCH, found '$(VERSION)')
endif

GIT_HASH   := $(shell git rev-parse --short=7 HEAD 2>/dev/null)
GIT_BRANCH := $(shell git rev-parse --abbrev-ref HEAD 2>/dev/null)
GIT_DATE   := $(shell git log -1 --format=%cs 2>/dev/null)
GIT_TAG    := $(shell git describe --tags --exact-match HEAD 2>/dev/null)
GIT_DIRTY  := $(if $(shell git status --porcelain 2>/dev/null),1,0)

# A source tree copied without its .git folder still builds
ifeq ($(GIT_HASH),)
GIT_HASH   := unknown
GIT_BRANCH := unknown
GIT_DATE   := unknown
endif

# Only a clean tree sitting exactly on the tag v<VERSION> may call itself that version
ifeq ($(GIT_TAG)/$(GIT_DIRTY),v$(VERSION)/0)
IS_RELEASE     := 1
VERSION_STRING := $(VERSION)
IMAGE_NAME     := $(PROJECT)-$(BOARD)-v$(VERSION)
else
IS_RELEASE     := 0
VERSION_STRING := $(VERSION)+g$(GIT_HASH)$(if $(filter 1,$(GIT_DIRTY)),.dirty)
IMAGE_NAME     := $(PROJECT)-$(BOARD)-v$(VERSION)-g$(GIT_HASH)$(if $(filter 1,$(GIT_DIRTY)),-dirty)
endif

# ---- Sources ----

KERNEL_DIR := third_party/FreeRTOS-Kernel

# Sets CPU_FLAGS, BOARD_DIR, BOARD_DEFINES, BOARD_SOURCES, VENDOR_SOURCES, VENDOR_INCLUDES, KERNEL_PORT_DIR
# and LINKER_SCRIPT
include firmware/bsp/$(BOARD)/board.mk

APP_SOURCES := \
    firmware/app/main.c \
    firmware/app/startup.c \
    firmware/app/task_table.c \
    firmware/app/console.c \
    firmware/app/commands.c \
    firmware/app/heartbeat.c

SERVICE_SOURCES := \
    firmware/services/cli/cli.c \
    firmware/services/cli/line_editor.c \
    firmware/services/log/log.c \
    firmware/services/version/version.c

OSAL_SOURCES := \
    firmware/osal/freertos/os.c

UTIL_SOURCES := \
    firmware/util/ringbuf.c

KERNEL_SOURCES := \
    $(KERNEL_DIR)/tasks.c \
    $(KERNEL_DIR)/queue.c \
    $(KERNEL_DIR)/list.c \
    $(KERNEL_PORT_DIR)/port.c

SOURCES := $(APP_SOURCES) $(SERVICE_SOURCES) $(OSAL_SOURCES) $(UTIL_SOURCES) $(BOARD_SOURCES) \
           $(VENDOR_SOURCES) $(KERNEL_SOURCES)
OBJECTS := $(patsubst %,$(OBJ_DIR)/%.o,$(basename $(SOURCES)))

# ---- Flags ----

# Optimised, with full debug information in the .elf
CFLAGS := $(CPU_FLAGS) -std=gnu11 -O2 -g3 -ffunction-sections -fdata-sections -fno-common \
          -DTORUS_BOARD_NAME='"$(BOARD)"'

# Project code is built with these; vendor code is not
WARNINGS := -Wall -Wextra -Wno-unused-parameter -Werror -Wundef -Wshadow -Wconversion -Wcast-qual \
            -Wswitch-default -Wformat=2 -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes

LDFLAGS := $(CPU_FLAGS) -T$(LINKER_SCRIPT) --specs=nano.specs -Wl,--gc-sections \
           -Wl,-Map=$(OBJ_DIR)/$(PROJECT).map,--cref -Wl,--print-memory-usage

DEFINES :=

# Each layer is compiled with its own include paths, so it can only include the headers it is allowed to
# depend on. Application and service code has no path to the vendor drivers

CONFIG_INCLUDES  := -Ifirmware/config
UTIL_INCLUDES    := -Ifirmware/util
BSP_INCLUDES     := -Ifirmware/bsp/include
KERNEL_INCLUDES  := -isystem $(KERNEL_DIR)/include -isystem $(KERNEL_PORT_DIR)
OSAL_INCLUDES    := -Ifirmware/osal -Ifirmware/osal/freertos $(KERNEL_INCLUDES)
SERVICE_INCLUDES := -Ifirmware/services/cli -Ifirmware/services/log -Ifirmware/services/version

$(OBJ_DIR)/firmware/app/%.o:      INCLUDES := -Ifirmware/app $(CONFIG_INCLUDES) $(SERVICE_INCLUDES) \
                                                $(OSAL_INCLUDES) $(BSP_INCLUDES) $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/services/%.o: INCLUDES := $(SERVICE_INCLUDES) $(CONFIG_INCLUDES) $(OSAL_INCLUDES) \
                                                $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/osal/%.o:     INCLUDES := $(OSAL_INCLUDES) $(CONFIG_INCLUDES)
$(OBJ_DIR)/firmware/util/%.o:     INCLUDES := $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/bsp/%.o:      INCLUDES := $(BSP_INCLUDES) -I$(BOARD_DIR) $(CONFIG_INCLUDES) \
                                                $(UTIL_INCLUDES) $(VENDOR_INCLUDES)
$(OBJ_DIR)/firmware/bsp/%.o:      DEFINES  := $(BOARD_DEFINES)
$(OBJ_DIR)/third_party/%.o:       INCLUDES := $(VENDOR_INCLUDES) $(KERNEL_INCLUDES) -I$(BOARD_DIR) \
                                                $(CONFIG_INCLUDES)
$(OBJ_DIR)/third_party/%.o:       DEFINES  := $(BOARD_DEFINES)
$(OBJ_DIR)/third_party/%.o:       WARNINGS := -w

# ---- Targets ----

ELF   := $(OBJ_DIR)/$(PROJECT).elf
IMAGE := $(BUILD_DIR)/$(IMAGE_NAME)

FORMAT_FILES := $(wildcard firmware/*/*.[ch] firmware/*/*/*.[ch])

.PHONY: all build flash clean format format-check check release release-ready checksums help FORCE
.DEFAULT_GOAL := all

all build: $(IMAGE).elf

# A change of flags or source lists rebuilds everything
$(OBJECTS): Makefile firmware/bsp/$(BOARD)/board.mk

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC  $<"
	$(Q)$(CC) $(CFLAGS) $(DEFINES) $(WARNINGS) $(INCLUDES) -MD -MP -c $< -o $@

$(OBJ_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	@echo "AS  $<"
	$(Q)$(CC) $(CPU_FLAGS) -c $< -o $@

$(ELF): $(OBJECTS) $(LINKER_SCRIPT)
	@echo "LD  $@"
	$(Q)$(CC) $(LDFLAGS) $(OBJECTS) -o $@

# The image under its versioned name, with .bin, .hex and .map next to it. Images of earlier versions go
$(IMAGE).elf: $(ELF)
	@mkdir -p $(BUILD_DIR)
	@rm -f $(BUILD_DIR)/$(PROJECT)-$(BOARD)-* $(BUILD_DIR)/SHA256SUMS
	@cp $(ELF) $(IMAGE).elf
	@cp $(OBJ_DIR)/$(PROJECT).map $(IMAGE).map
	@$(OBJCOPY) -O binary $(ELF) $(IMAGE).bin
	@$(OBJCOPY) -O ihex $(ELF) $(IMAGE).hex
	@echo "Torus $(VERSION_STRING) -> $(IMAGE).elf"

# The version reaches the code as defines on version.c alone. The stamp file is rewritten only when the version
# text changes, so version.c is recompiled exactly when it has to be
VERSION_OBJECT := $(OBJ_DIR)/firmware/services/version/version.o
VERSION_STAMP  := $(OBJ_DIR)/version.txt
VERSION_TEXT   := $(VERSION_STRING) $(GIT_BRANCH) $(GIT_DATE)

$(VERSION_STAMP): FORCE
	@mkdir -p $(dir $@)
	@echo "$(VERSION_TEXT)" | cmp -s - $@ || echo "$(VERSION_TEXT)" > $@

$(VERSION_OBJECT): $(VERSION_STAMP)
$(VERSION_OBJECT): DEFINES := \
    -DVERSION_MAJOR=$(word 1,$(VERSION_PARTS))U \
    -DVERSION_MINOR=$(word 2,$(VERSION_PARTS))U \
    -DVERSION_PATCH=$(word 3,$(VERSION_PARTS))U \
    -DVERSION_STRING='"$(VERSION_STRING)"' \
    -DVERSION_GIT_HASH='"$(GIT_HASH)"' \
    -DVERSION_GIT_BRANCH='"$(GIT_BRANCH)"' \
    -DVERSION_COMMIT_DATE='"$(GIT_DATE)"' \
    -DVERSION_IS_DIRTY=$(GIT_DIRTY) \
    -DVERSION_IS_RELEASE=$(IS_RELEASE)

flash: $(IMAGE).elf
	STM32_Programmer_CLI -c port=SWD mode=UR -w $(IMAGE).elf -v -rst

clean:
	rm -rf $(BUILD_DIR)

format:
	clang-format -i $(FORMAT_FILES)

format-check:
	@clang-format --dry-run --Werror $(FORMAT_FILES)
	@echo "Formatting is clean"

check:
	@$(MAKE) format-check
	@$(MAKE) all

release:
	@$(MAKE) release-ready
	@$(MAKE) check
	@$(MAKE) checksums

release-ready:
ifeq ($(GIT_DIRTY),1)
	@echo "The tree has uncommitted changes; commit them before a release"
	@exit 1
else ifneq ($(IS_RELEASE),1)
	@echo "HEAD is not tagged v$(VERSION); tag it first: git tag -a v$(VERSION) -m \"<what this version adds>\""
	@exit 1
endif

checksums: $(IMAGE).elf
	@cd $(BUILD_DIR) && sha256sum $(IMAGE_NAME).elf $(IMAGE_NAME).bin $(IMAGE_NAME).hex $(IMAGE_NAME).map > SHA256SUMS
	@echo "Release $(VERSION_STRING) is in $(BUILD_DIR)"

help:
	@echo "Usage: build <command>"
	@echo
	@echo "  build     Build the firmware"
	@echo "  flash     Build, then program the board"
	@echo "  clean     Remove the build folder"
	@echo "  format    Format the sources with clang-format"
	@echo "  check     Check formatting, then build with warnings as errors"
	@echo "  release   Run check, then checksum the image of a tagged commit"
	@echo "  help      Show this text"
	@echo
	@echo "Images are written to build/."

FORCE:

-include $(OBJECTS:.o=.d)

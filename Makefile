# This Makefile builds the Torus firmware.
#
# Use build.sh or build.bat to run it. It can also be called directly:
#   make [BOARD=<board>] [V=1] <target>
# Run "make help" to list the targets. The recipes need a POSIX shell. On Windows build.bat provides one.

ifneq ($(shell echo "sh"),sh)
$(error This Makefile needs a POSIX shell. On Windows it must be run through build.bat)
endif

PRODUCT := Torus
BOARD   ?= nucleo_h743zi

# Images go to build/ and the object files are below it
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj/$(BOARD)

CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy

MAKEFLAGS += --no-print-directory

# When "clean" is given together with other targets, they run one after the other in the given order
ifneq ($(filter clean,$(MAKECMDGOALS)),)
.NOTPARALLEL:
endif

empty :=
space := $(empty) $(empty)
comma := ,

# Setting V=1 shows the full command line of every step
ifeq ($(V),1)
Q :=
else
Q := @
endif

# ---- Version ----

# The version is taken from the VERSION file and from the state of the git repository

VERSION       := $(strip $(file < VERSION))
VERSION_PARTS := $(subst ., ,$(VERSION))

ifneq ($(words $(VERSION_PARTS)),3)
$(error The VERSION file must contain MAJOR.MINOR.PATCH but it contains '$(VERSION)')
endif

# The git queries are skipped when no target builds anything, which keeps those commands fast
BUILD_GOALS := $(filter-out help clean format format-check,$(or $(MAKECMDGOALS),all))
ifneq ($(BUILD_GOALS),)
GIT_HASH   := $(shell git rev-parse --short=7 HEAD 2>/dev/null)
GIT_BRANCH := $(shell git rev-parse --abbrev-ref HEAD 2>/dev/null)
GIT_DATE   := $(shell git log -1 --format=%cs 2>/dev/null)
GIT_TAG    := $(shell git describe --tags --exact-match HEAD 2>/dev/null)
GIT_DIRTY  := $(if $(shell git status --porcelain 2>/dev/null),1,0)
endif

# The build still works when the source tree was copied without its .git folder
ifeq ($(GIT_HASH),)
GIT_HASH   := unknown
GIT_BRANCH := unknown
GIT_DATE   := unknown
endif

# The plain version number is only used when the tree is clean and HEAD is exactly on the tag v<VERSION>
ifeq ($(GIT_TAG)/$(GIT_DIRTY),v$(VERSION)/0)
IS_RELEASE     := 1
VERSION_STRING := $(VERSION)
else
IS_RELEASE     := 0
VERSION_STRING := $(VERSION)-g$(GIT_HASH)$(if $(filter 1,$(GIT_DIRTY)),-dirty)
endif

# One name identifies a build everywhere: in the prompt, on the boot screen and in the image file names
VERSION_NAME := $(PRODUCT)-v$(VERSION_STRING)
IMAGE_NAME   := $(VERSION_NAME)-$(BOARD)

# ---- Sources ----

KERNEL_DIR := firmware/third_party/FreeRTOS-Kernel

# The board file sets these variables: CPU_FLAGS, BOARD_DIR, BOARD_INCLUDES, BOARD_DEFINES, BOARD_SOURCES,
# VENDOR_SOURCES, VENDOR_INCLUDES, KERNEL_PORT_DIR and LINKER_SCRIPT
include firmware/bsp/$(BOARD)/config/Bsp_Board.mk

APP_SOURCES := \
    firmware/app/main/App_Main.c \
    firmware/app/startup/App_SystemStartup.c \
    firmware/app/startup/App_TaskRegistry.c \
    firmware/app/startup/App_Task.c \
    firmware/app/console/App_ConsoleTask.c \
    firmware/app/console/App_BootScreen.c \
    firmware/app/console/App_ConsoleCommands.c \
    firmware/app/heartbeat/App_HeartbeatTask.c \
    firmware/app/debug/App_DebugTask.c

SERVICE_SOURCES := \
    firmware/services/cli/Srv_Cli.c \
    firmware/services/cli/Srv_LineEditor.c \
    firmware/services/log/Srv_Log.c \
    firmware/services/version/Srv_Version.c

OSAL_SOURCES := \
    firmware/osal/freertos/Osal_FreeRtos.c

UTIL_SOURCES := \
    firmware/util/Util_RingBuffer.c

KERNEL_SOURCES := \
    $(KERNEL_DIR)/tasks.c \
    $(KERNEL_DIR)/queue.c \
    $(KERNEL_DIR)/list.c \
    $(KERNEL_DIR)/timers.c \
    $(KERNEL_DIR)/event_groups.c \
    $(KERNEL_PORT_DIR)/port.c

SOURCES := $(APP_SOURCES) $(SERVICE_SOURCES) $(OSAL_SOURCES) $(UTIL_SOURCES) $(BOARD_SOURCES) \
           $(VENDOR_SOURCES) $(KERNEL_SOURCES)
OBJECTS := $(patsubst %,$(OBJ_DIR)/%.o,$(basename $(SOURCES)))

# ---- Flags ----

# The code is optimised and the .elf file contains the full debug information
CFLAGS := $(CPU_FLAGS) -std=gnu11 -O2 -g3 -ffunction-sections -fdata-sections -fno-common \
          -DTORUS_BOARD_NAME='"$(BOARD)"'

# These warnings apply to the project code. The vendor code is built without them
WARNINGS := -Wall -Wextra -Wno-unused-parameter -Werror -Wundef -Wshadow -Wconversion -Wcast-qual \
            -Wswitch-default -Wformat=2 -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes

LDFLAGS := $(CPU_FLAGS) -T$(LINKER_SCRIPT) --specs=nano.specs -Wl,--gc-sections \
           -Wl,-Map=$(OBJ_DIR)/$(PRODUCT).map,--cref -Wl,--print-memory-usage

DEFINES :=

# Each layer is compiled with its own include paths. This means that a layer can only include the headers
# that it is allowed to depend on. The application code and the service code have no include path to the
# vendor drivers

APP_INCLUDES     := -Ifirmware/app/main -Ifirmware/app/startup -Ifirmware/app/console -Ifirmware/app/heartbeat \
                    -Ifirmware/app/debug
CONFIG_INCLUDES  := -Ifirmware/config
UTIL_INCLUDES    := -Ifirmware/util
BSP_INCLUDES     := -Ifirmware/bsp/include
KERNEL_INCLUDES  := -isystem $(KERNEL_DIR)/include -isystem $(KERNEL_PORT_DIR)
OSAL_INCLUDES    := -Ifirmware/osal -Ifirmware/osal/freertos $(KERNEL_INCLUDES)
SERVICE_INCLUDES := -Ifirmware/services/cli -Ifirmware/services/log -Ifirmware/services/version

$(OBJ_DIR)/firmware/app/%.o:      INCLUDES := $(APP_INCLUDES) $(CONFIG_INCLUDES) $(SERVICE_INCLUDES) \
                                                $(OSAL_INCLUDES) $(BSP_INCLUDES) $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/services/%.o: INCLUDES := $(SERVICE_INCLUDES) $(CONFIG_INCLUDES) $(OSAL_INCLUDES) \
                                                $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/osal/%.o:     INCLUDES := $(OSAL_INCLUDES) $(CONFIG_INCLUDES)
$(OBJ_DIR)/firmware/util/%.o:     INCLUDES := $(UTIL_INCLUDES)
$(OBJ_DIR)/firmware/bsp/%.o:      INCLUDES := $(BSP_INCLUDES) $(BOARD_INCLUDES) $(CONFIG_INCLUDES) \
                                                $(UTIL_INCLUDES) $(VENDOR_INCLUDES)
$(OBJ_DIR)/firmware/bsp/%.o:      DEFINES  := $(BOARD_DEFINES)
$(OBJ_DIR)/firmware/third_party/%.o:       INCLUDES := $(VENDOR_INCLUDES) $(KERNEL_INCLUDES) $(BOARD_INCLUDES) \
                                                $(CONFIG_INCLUDES)
$(OBJ_DIR)/firmware/third_party/%.o:       DEFINES  := $(BOARD_DEFINES)
$(OBJ_DIR)/firmware/third_party/%.o:       WARNINGS := -w

# ---- Targets ----

ELF   := $(OBJ_DIR)/$(PRODUCT).elf

# The compile database lets editors such as clangd use the same flags as the build. Each compile step writes its
# own entry next to its object file, and the database collects the entries of all C files
DATABASE  := $(BUILD_DIR)/compile_commands.json
C_OBJECTS := $(patsubst %,$(OBJ_DIR)/%.o,$(basename $(filter %.c,$(SOURCES))))

# Turns a compile command into one database entry. The shell quotes are removed and the double quotes are escaped,
# so that each word of the command becomes one JSON string
compile_arguments = $(subst $(space),$(comma),$(foreach word,$(subst ',,$(1)),"$(subst ",\",$(word))"))
compile_entry     = {"directory":"$(CURDIR)","file":"$(1)","arguments":[$(call compile_arguments,$(2))]}
IMAGE := $(BUILD_DIR)/$(IMAGE_NAME)

# The vendor code is not formatted
FORMAT_FILES := $(filter-out firmware/third_party/%,\
                $(wildcard firmware/*/*.[ch] firmware/*/*/*.[ch] firmware/*/*/*/*.[ch]))

.PHONY: all build flash clean format format-check check release release-ready help FORCE
.DEFAULT_GOAL := all

all build: $(IMAGE).elf $(DATABASE)

# Everything is rebuilt when the flags or the source lists change
$(OBJECTS): Makefile firmware/bsp/$(BOARD)/config/Bsp_Board.mk

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC  $<"
	$(Q)$(CC) $(CFLAGS) $(DEFINES) $(WARNINGS) $(INCLUDES) -MD -MP -c $< -o $@
	@printf '%s\n' '$(call compile_entry,$<,$(CC) $(CFLAGS) $(DEFINES) $(WARNINGS) $(INCLUDES) -c $< -o $@)' > $@.json

$(OBJ_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	@echo "AS  $<"
	$(Q)$(CC) $(CPU_FLAGS) -c $< -o $@

$(DATABASE): $(C_OBJECTS)
	@{ echo "["; cat $(addsuffix .json,$(C_OBJECTS)) | sed '$$!s/$$/,/'; echo "]"; } > $@

$(ELF): $(OBJECTS) $(LINKER_SCRIPT)
	@echo "LD  $@"
	$(Q)$(CC) $(LDFLAGS) $(OBJECTS) -o $@

# This rule copies the image to build/ under its versioned name and creates the .bin, .hex and .map files next
# to it. The image files of earlier versions are deleted first so that build/ only holds the current version
$(IMAGE).elf: $(ELF)
	@mkdir -p $(BUILD_DIR)
	@rm -f $(BUILD_DIR)/$(PRODUCT)-v*-$(BOARD).* $(BUILD_DIR)/SHA256SUMS
	@cp $(ELF) $(IMAGE).elf
	@cp $(OBJ_DIR)/$(PRODUCT).map $(IMAGE).map
	@$(OBJCOPY) -O binary $(ELF) $(IMAGE).bin
	@$(OBJCOPY) -O ihex $(ELF) $(IMAGE).hex
	@echo "$(VERSION_NAME) -> $(IMAGE).elf"

# The version is passed to the code as defines that are only given to Srv_Version.c. The stamp file is only
# rewritten when the version text changes. This means that Srv_Version.c is only recompiled when the version has
# changed
VERSION_OBJECT := $(OBJ_DIR)/firmware/services/version/Srv_Version.o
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
    -DVERSION_NAME='"$(VERSION_NAME)"' \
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
	@cd $(BUILD_DIR) && sha256sum $(IMAGE_NAME).elf $(IMAGE_NAME).bin $(IMAGE_NAME).hex $(IMAGE_NAME).map > SHA256SUMS
	@echo "Release $(VERSION_NAME) is in $(BUILD_DIR)"

release-ready:
ifeq ($(GIT_DIRTY),1)
	@echo "The tree has uncommitted changes. Commit them before making a release."
	@exit 1
else ifneq ($(IS_RELEASE),1)
	@echo "HEAD is not tagged v$(VERSION). Tag it first with: git tag -a v$(VERSION) -m \"<what this version adds>\""
	@exit 1
endif

# The help text is printed by make itself, without starting a shell for every line
define HELP_TEXT
Usage: build <command>

  build     Build the firmware
  flash     Build the firmware and then program the board
  clean     Remove the build folder
  format    Format the source files with clang-format
  check     Check the formatting and then build with warnings as errors
  release   Build the image of a tagged version and write its checksums
  help      Show this text

The images are written to build/.
endef

help:
	$(info $(HELP_TEXT))
	@true

FORCE:

-include $(OBJECTS:.o=.d)

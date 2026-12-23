# Kindle PW4 Baby Early-Education Game Suite (Plan A)
# Supports:
#   make host        - native simulator / PGM dumper
#   make test        - host unit tests + maze solvability + playthrough
#   make armhf       - static ARMv7 hardfp binary (PW4 firmware >= 5.16.3)
#   make armel       - static ARMv7 softfp/eabi binary (PW4 firmware <= 5.16.2.1.1)
#   make package     - build selected ARCH_ABI (default: armhf) into dist/babygame/
#   make package-all - build both ABIs into dist/babygame/, dist/babygame-armhf/, dist/babygame-armel/
#   make clean       - remove build/ and dist/ (preserves .toolchain/)

ARCH_ABI ?= armhf

ROOT_DIR      := $(CURDIR)
BUILD_DIR     := $(ROOT_DIR)/build
DIST_DIR      := $(ROOT_DIR)/dist
TOOLCHAIN_DIR := $(ROOT_DIR)/.toolchain
ZIG_BIN       := $(TOOLCHAIN_DIR)/zig/zig
ZIG_CACHE_DIR := $(TOOLCHAIN_DIR)/zig-cache
ZIG_TMP_DIR   := $(TOOLCHAIN_DIR)/tmp

FBINK_DIR     := $(ROOT_DIR)/third_party/FBInk
FBINK_SRCS    := $(FBINK_DIR)/fbink.c \
                 $(FBINK_DIR)/cutef8/utf8.c \
                 $(FBINK_DIR)/cutef8/dfa.c \
                 $(FBINK_DIR)/qimagescale/qimagescale.c
FBINK_CPPFLAGS := -DFBINK_FOR_KINDLE -DFBINK_MINIMAL -DFBINK_WITH_DRAW -DFBINK_WITH_IMAGE \
                  -DFBINK_QIS_NO_SIMD -D_REENTRANT=1 -D_GNU_SOURCE -DFBINK_VERSION=\"1.25.0\" \
                  -I$(FBINK_DIR)
FBINK_CFLAGS   := -std=gnu11 -O2 -Wno-unused-function -Wno-unused-parameter \
                  -Wno-sign-compare -Wno-missing-field-initializers -Wno-implicit-fallthrough

APP_SRCS := src/main.c \
            src/hal_display.c \
            src/hal_input.c \
            src/gfx_draw.c \
            src/parent_ui.c \
            src/games/g1_tap_flip.c \
            src/games/g2_giant_ball.c \
            src/games/g3_peekaboo.c \
            src/games/g4_star_sky.c \
            src/games/g5_finger_draw.c \
            src/games/g6_two_choice.c \
            src/games/g7_odd_one_out.c \
            src/games/g8_rabbit_maze.c \
            src/games/g9_day_night.c \
            src/games/g10_bubble_pop.c \
            src/games/g11_sticker_stamp.c \
            src/games/g12_feed_animal.c \
            src/games/g13_shadow_match.c \
            src/games/g14_memory_flip.c \
            src/games/g15_size_order.c \
            src/games/g16_connect_dots.c

LIB_SRCS := $(filter-out src/main.c,$(APP_SRCS))
TEST_SRCS := tests/test_suite.c $(LIB_SRCS)

APP_CPPFLAGS := -Isrc -I$(FBINK_DIR) -D_POSIX_C_SOURCE=200809L
APP_CFLAGS   := -std=c11 -Wall -Wextra -Werror -O2

# Host toolchain
HOST_CC ?= gcc
HOST_BUILD := $(BUILD_DIR)/host

# Cross toolchain auto-detection: prefer system arm-linux-gnueabi*-gcc, else local Zig
ARMHF_GCC := $(shell command -v arm-linux-gnueabihf-gcc 2>/dev/null)
ARMEL_GCC := $(shell command -v arm-linux-gnueabi-gcc 2>/dev/null)

ZIG_ENV = ZIG_GLOBAL_CACHE_DIR="$(ZIG_CACHE_DIR)" ZIG_LOCAL_CACHE_DIR="$(ZIG_CACHE_DIR)" TMPDIR="$(ZIG_TMP_DIR)"

ifeq ($(strip $(ARMHF_GCC)),)
  ARMHF_CC      := $(ZIG_ENV) $(ZIG_BIN) cc -target arm-linux-musleabihf -mcpu=cortex_a9 -fno-sanitize=undefined
  ARMHF_AR      := $(ZIG_ENV) $(ZIG_BIN) ar
  ARMHF_ARCH_FL :=
else
  ARMHF_CC      := $(ARMHF_GCC)
  ARMHF_AR      := arm-linux-gnueabihf-ar
  ARMHF_ARCH_FL := -march=armv7-a -mtune=cortex-a9 -mfpu=vfpv3-d16 -mfloat-abi=hard
endif

ifeq ($(strip $(ARMEL_GCC)),)
  ARMEL_CC      := $(ZIG_ENV) $(ZIG_BIN) cc -target arm-linux-musleabi -mcpu=cortex_a9 -fno-sanitize=undefined
  ARMEL_AR      := $(ZIG_ENV) $(ZIG_BIN) ar
  ARMEL_ARCH_FL :=
else
  ARMEL_CC      := $(ARMEL_GCC)
  ARMEL_AR      := arm-linux-gnueabi-ar
  ARMEL_ARCH_FL := -march=armv7-a -mtune=cortex-a9 -mfpu=vfpv3-d16 -mfloat-abi=softfp
endif

ARMHF_BUILD := $(BUILD_DIR)/armhf
ARMEL_BUILD := $(BUILD_DIR)/armel

ARMHF_FBINK_OBJS := $(patsubst $(FBINK_DIR)/%.c,$(ARMHF_BUILD)/fbink/%.o,$(FBINK_SRCS))
ARMEL_FBINK_OBJS := $(patsubst $(FBINK_DIR)/%.c,$(ARMEL_BUILD)/fbink/%.o,$(FBINK_SRCS))
ARMHF_APP_OBJS   := $(patsubst %.c,$(ARMHF_BUILD)/app/%.o,$(APP_SRCS))
ARMEL_APP_OBJS   := $(patsubst %.c,$(ARMEL_BUILD)/app/%.o,$(APP_SRCS))

.PHONY: all host test armhf armel package package-all assets clean

all: $(ARCH_ABI)

assets:
	python3 tools/gen_assets.py

host: $(HOST_BUILD)/babygame_host

$(HOST_BUILD)/babygame_host: $(APP_SRCS) | $(HOST_BUILD)
	$(HOST_CC) $(APP_CPPFLAGS) -DHOST_BUILD $(APP_CFLAGS) -o $@ $(APP_SRCS) -lm

$(HOST_BUILD):
	mkdir -p $(HOST_BUILD)

test: $(HOST_BUILD)/test_suite
	$(HOST_BUILD)/test_suite

$(HOST_BUILD)/test_suite: $(TEST_SRCS) | $(HOST_BUILD)
	$(HOST_CC) $(APP_CPPFLAGS) -DHOST_BUILD $(APP_CFLAGS) -o $@ $(TEST_SRCS) -lm

# --- ARMHF ---
armhf: $(ARMHF_BUILD)/babygame_pw4

$(ARMHF_BUILD)/fbink/%.o: $(FBINK_DIR)/%.c
	@mkdir -p $(dir $@) $(ZIG_CACHE_DIR) $(ZIG_TMP_DIR)
	$(ARMHF_CC) $(ARMHF_ARCH_FL) $(FBINK_CPPFLAGS) $(FBINK_CFLAGS) -c $< -o $@

$(ARMHF_BUILD)/libfbink.a: $(ARMHF_FBINK_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(ARMHF_AR) rcs $@ $^

$(ARMHF_BUILD)/app/%.o: %.c
	@mkdir -p $(dir $@) $(ZIG_CACHE_DIR) $(ZIG_TMP_DIR)
	$(ARMHF_CC) $(ARMHF_ARCH_FL) $(APP_CPPFLAGS) $(APP_CFLAGS) -c $< -o $@

$(ARMHF_BUILD)/babygame_pw4: $(ARMHF_APP_OBJS) $(ARMHF_BUILD)/libfbink.a
	@mkdir -p $(dir $@)
	$(ARMHF_CC) $(ARMHF_ARCH_FL) -static -o $@ $(ARMHF_APP_OBJS) $(ARMHF_BUILD)/libfbink.a -lm

# --- ARMEL ---
armel: $(ARMEL_BUILD)/babygame_pw4

$(ARMEL_BUILD)/fbink/%.o: $(FBINK_DIR)/%.c
	@mkdir -p $(dir $@) $(ZIG_CACHE_DIR) $(ZIG_TMP_DIR)
	$(ARMEL_CC) $(ARMEL_ARCH_FL) $(FBINK_CPPFLAGS) $(FBINK_CFLAGS) -c $< -o $@

$(ARMEL_BUILD)/libfbink.a: $(ARMEL_FBINK_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(ARMEL_AR) rcs $@ $^

$(ARMEL_BUILD)/app/%.o: %.c
	@mkdir -p $(dir $@) $(ZIG_CACHE_DIR) $(ZIG_TMP_DIR)
	$(ARMEL_CC) $(ARMEL_ARCH_FL) $(APP_CPPFLAGS) $(APP_CFLAGS) -c $< -o $@

$(ARMEL_BUILD)/babygame_pw4: $(ARMEL_APP_OBJS) $(ARMEL_BUILD)/libfbink.a
	@mkdir -p $(dir $@)
	$(ARMEL_CC) $(ARMEL_ARCH_FL) -static -o $@ $(ARMEL_APP_OBJS) $(ARMEL_BUILD)/libfbink.a -lm

define INSTALL_PKG
	rm -rf "$(2)"
	mkdir -p "$(2)"
	cp "$(1)" "$(2)/babygame_pw4"
	cp kual/config.xml kual/menu.json kual/run.sh kual/BabyGame.sh "$(2)/"
	chmod +x "$(2)/babygame_pw4" "$(2)/run.sh" "$(2)/BabyGame.sh"
endef

package: $(ARCH_ABI)
	$(call INSTALL_PKG,$(BUILD_DIR)/$(ARCH_ABI)/babygame_pw4,$(DIST_DIR)/babygame)

package-all: armhf armel
	$(call INSTALL_PKG,$(ARMHF_BUILD)/babygame_pw4,$(DIST_DIR)/babygame)
	$(call INSTALL_PKG,$(ARMHF_BUILD)/babygame_pw4,$(DIST_DIR)/babygame-armhf)
	$(call INSTALL_PKG,$(ARMEL_BUILD)/babygame_pw4,$(DIST_DIR)/babygame-armel)

clean:
	rm -rf $(BUILD_DIR) $(DIST_DIR)

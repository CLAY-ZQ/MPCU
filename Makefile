#################################################################
#  Makefile2 for MPCU Main Control Board
#  Copyright (c) 2003-2024 Ke Hengzhong <kehengzhong@hotmail.com>
#  All rights reserved. See MIT LICENSE for redistribution.
#################################################################

ROOT := .
FRAMEWORK := $(ROOT)/Framework

#################################################################
#  Cross-compilation toolchain for i.MX Cortex-A7

CC = arm-poky-linux-gnueabi-gcc -march=armv7ve -mfpu=neon  -mfloat-abi=hard -mcpu=cortex-a7 --sysroot=/opt/fsl-imx-x11/4.1.15-2.0.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi
AR = arm-poky-linux-gnueabi-ar

#################################################################
#  Paths

adif_inc = $(FRAMEWORK)/adif/include
adif_src = $(FRAMEWORK)/adif/src

epump_inc = $(FRAMEWORK)/include
epump_src = $(FRAMEWORK)/src

obj = $(ROOT)/obj
bin = $(ROOT)/bin

#################################################################
#  Compile flags

IFLAGS = -I$(adif_inc) -I$(epump_inc)
CFLAGS = -Wall -O2
LDFLAGS = -lpthread -lm -lrt

# Linux on ARM with epoll
DEFS = -DUNIX -D_LINUX_ -DHAVE_EPOLL -DHAVE_EVENTFD

ifeq ($(MAKECMDGOALS), debug)
  DEFS += -D_DEBUG
  CFLAGS += -g
endif

CFLAGS += $(DEFS)

RM = rm -f
COMPILE.c = $(CC) $(CFLAGS) $(IFLAGS) -c
LINK = $(CC) $(CFLAGS) $(IFLAGS) -o

#################################################################
#  Source files

adif_sources = $(wildcard $(adif_src)/*.c)
epump_sources = $(wildcard $(epump_src)/*.c)

adif_objs = $(patsubst $(adif_src)/%.c,$(obj)/adif/%.o,$(adif_sources))
epump_objs = $(patsubst $(epump_src)/%.c,$(obj)/epump/%.o,$(epump_sources))

# Main application
main_src = $(ROOT)/main.c
main_obj = $(obj)/main.o

all_objs = $(main_obj) $(epump_objs) $(adif_objs)

# Output executable
target = $(bin)/mpcu

#################################################################
#  Rules

.PHONY: all clean debug

all: $(target)

debug: $(target)

clean:
	$(RM) -r $(obj)
	$(RM) -r $(bin)

$(target): $(all_objs)
	@mkdir -p $(bin)
	$(LINK) $@ $^ $(LDFLAGS)

$(obj)/main.o: $(main_src)
	@mkdir -p $(obj)
	$(COMPILE.c) $< -o $@

$(obj)/epump/%.o: $(epump_src)/%.c
	@mkdir -p $(obj)/epump
	$(COMPILE.c) $< -o $@

$(obj)/adif/%.o: $(adif_src)/%.c
	@mkdir -p $(obj)/adif
	$(COMPILE.c) $< -o $@

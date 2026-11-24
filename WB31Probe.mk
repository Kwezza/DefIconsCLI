ifneq ($(strip $(VBCC)),)
CC = $(VBCC)/bin/vc
else
CC = vc
endif

CPU ?= 68000
BUILD_DIR = build
PROBE_SOURCE = WB31Probe.c
PROBE_OBJECT = $(BUILD_DIR)/WB31Probe.o
PROBE_TARGET = $(BUILD_DIR)/WB31Probe
PROBE_CFLAGS = +aos68k -c99 -cpu=$(CPU) -O2 -size
PROBE_LDFLAGS = +aos68k -cpu=$(CPU) -O2 -size -final -lamiga -lauto

.PHONY: all clean

all: $(PROBE_TARGET)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(PROBE_OBJECT): $(PROBE_SOURCE) | $(BUILD_DIR)
	$(CC) $(PROBE_CFLAGS) -c $< -o $@

$(PROBE_TARGET): $(PROBE_OBJECT)
	$(CC) $(PROBE_LDFLAGS) -o $@ $<

clean:
	@if exist "build\WB31Probe.o" del /Q "build\WB31Probe.o"
	@if exist "build\WB31Probe" del /Q "build\WB31Probe"

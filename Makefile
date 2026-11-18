ifneq ($(strip $(VBCC)),)
CC = $(VBCC)/bin/vc
else
CC = vc
endif
HOST_CC = gcc
CPU ?= 68000

BUILD_DIR = build
TARGET = $(BUILD_DIR)/DefIconsCLI
HOST_TEST = tests/test_parser.exe
HOST_RESOLVER_TEST = tests/test_icon_resolver.exe
HOST_CLONE_TEST = tests/test_icon_clone.exe
HOST_MUTATION_TEST = tests/test_icon_mutation.exe

AMIGA_CFLAGS = +aos68k -c99 -cpu=$(CPU) -O2 -size -Isrc
AMIGA_LDFLAGS = +aos68k -cpu=$(CPU) -O2 -size -final -lamiga -lauto
HOST_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Isrc

AMIGA_OBJECTS = \
	$(BUILD_DIR)/main.o \
	$(BUILD_DIR)/deficons_parser.o \
	$(BUILD_DIR)/commands.o \
	$(BUILD_DIR)/icon_resolver.o \
	$(BUILD_DIR)/icon_resolver_amiga.o \
	$(BUILD_DIR)/icon_clone.o \
	$(BUILD_DIR)/icon_mutation.o \
	$(BUILD_DIR)/icon_clone_amiga.o

.PHONY: all clean test test-sample test-amiga-clone test-amiga-icon-formats

all: $(TARGET)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(TARGET): $(AMIGA_OBJECTS)
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(AMIGA_OBJECTS)

$(BUILD_DIR)/main.o: src/main.c src/commands.h src/deficons_parser.h src/deficons_types.h src/icon_resolver.h src/icon_resolver_amiga.h src/icon_clone.h src/icon_clone_amiga.h src/icon_mutation.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_resolver.o: src/icon_resolver.c src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_resolver_amiga.o: src/icon_resolver_amiga.c src/icon_resolver_amiga.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_parser.o: src/deficons_parser.c src/deficons_parser.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/commands.o: src/commands.c src/commands.h src/deficons_types.h src/icon_resolver.h src/icon_clone.h src/icon_mutation.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_clone.o: src/icon_clone.c src/icon_clone.h src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_mutation.o: src/icon_mutation.c src/icon_mutation.h src/icon_clone.h src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_clone_amiga.o: src/icon_clone_amiga.c src/icon_clone_amiga.h src/icon_clone.h src/icon_mutation.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_icon_clone_amiga.o: tests/test_icon_clone_amiga.c src/icon_clone_amiga.h src/icon_clone.h src/icon_mutation.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_icon_clone_amiga: $(BUILD_DIR)/test_icon_clone_amiga.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

test-amiga-clone: $(BUILD_DIR)/test_icon_clone_amiga

$(BUILD_DIR)/test_icon_formats_amiga: $(BUILD_DIR)/test_icon_clone_amiga.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

test-amiga-icon-formats: $(BUILD_DIR)/test_icon_formats_amiga

$(HOST_TEST): tests/test_parser.c src/deficons_parser.c src/deficons_parser.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_parser.c src/deficons_parser.c

$(HOST_RESOLVER_TEST): tests/test_icon_resolver.c src/commands.c src/commands.h src/icon_clone.c src/icon_clone.h src/icon_mutation.c src/icon_mutation.h src/icon_resolver.c src/icon_resolver.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_resolver.c src/commands.c src/icon_clone.c src/icon_mutation.c src/icon_resolver.c

$(HOST_CLONE_TEST): tests/test_icon_clone.c src/icon_clone.c src/icon_clone.h src/icon_resolver.c src/icon_resolver.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_clone.c src/icon_clone.c src/icon_resolver.c

$(HOST_MUTATION_TEST): tests/test_icon_mutation.c src/icon_mutation.c src/icon_mutation.h src/icon_resolver.c src/icon_resolver.h src/icon_clone.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_mutation.c src/icon_mutation.c src/icon_resolver.c

test: $(HOST_TEST) $(HOST_RESOLVER_TEST) $(HOST_CLONE_TEST) $(HOST_MUTATION_TEST)
	$(HOST_TEST)
	$(HOST_RESOLVER_TEST)
	$(HOST_CLONE_TEST)
	$(HOST_MUTATION_TEST)

test-sample: $(HOST_TEST)
	@if "$(SAMPLE)"=="" (echo Set SAMPLE to an archived deficons.prefs path.& exit /b 1)
	$(HOST_TEST) --sample "$(SAMPLE)"

clean:
	@if exist "build\DefIconsCLI" del /Q "build\DefIconsCLI"
	@if exist "build\test_icon_clone_amiga" del /Q "build\test_icon_clone_amiga"
	@if exist "build\test_icon_formats_amiga" del /Q "build\test_icon_formats_amiga"
	@if exist "build\*.o" del /Q "build\*.o"
	@if exist "tests\test_parser.exe" del /Q "tests\test_parser.exe"
	@if exist "tests\test_icon_resolver.exe" del /Q "tests\test_icon_resolver.exe"
	@if exist "tests\test_icon_clone.exe" del /Q "tests\test_icon_clone.exe"
	@if exist "tests\test_icon_mutation.exe" del /Q "tests\test_icon_mutation.exe"

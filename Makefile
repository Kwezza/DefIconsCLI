# Build the AmigaOS production executable only.
ifneq ($(strip $(VBCC)),)
CC = $(VBCC)/bin/vc
else
CC = vc
endif

.DEFAULT_GOAL := all
CPU ?= 68000

BUILD_DIR = build
BIN_DIR = bin/amiga
TARGET = $(BIN_DIR)/DefIconsCLI

AMIGA_CFLAGS = +aos68k -c99 -cpu=$(CPU) -O2 -size -Isrc
AMIGA_LDFLAGS = +aos68k -cpu=$(CPU) -O2 -size -final -lamiga -lauto

# Keep the production object list authoritative for both linking and cleanup.
AMIGA_OBJECTS = \
	$(BUILD_DIR)/main.o \
	$(BUILD_DIR)/deficons_backup_amiga.o \
	$(BUILD_DIR)/deficons_backup_args.o \
	$(BUILD_DIR)/deficons_output_protection.o \
	$(BUILD_DIR)/deficons_diagnostics.o \
	$(BUILD_DIR)/deficons_requester.o \
	$(BUILD_DIR)/deficons_database.o \
	$(BUILD_DIR)/deficons_parser.o \
	$(BUILD_DIR)/deficons_ini.o \
	$(BUILD_DIR)/deficons_compatibility.o \
	$(BUILD_DIR)/deficons_workbench.o \
	$(BUILD_DIR)/deficons_workbench_amiga.o \
	$(BUILD_DIR)/deficons_import_args.o \
	$(BUILD_DIR)/deficons_import_amiga.o \
	$(BUILD_DIR)/deficons_merge.o \
	$(BUILD_DIR)/deficons_serializer.o \
	$(BUILD_DIR)/commands.o \
	$(BUILD_DIR)/deficons_check.o \
	$(BUILD_DIR)/deficons_check_amiga.o \
	$(BUILD_DIR)/icon_resolver.o \
	$(BUILD_DIR)/icon_resolver_amiga.o \
	$(BUILD_DIR)/deficons_test.o \
	$(BUILD_DIR)/deficons_test_amiga.o \
	$(BUILD_DIR)/icon_clone.o \
	$(BUILD_DIR)/icon_mutation.o \
	$(BUILD_DIR)/icon_tooltypes.o \
	$(BUILD_DIR)/icon_clone_amiga.o

.PHONY: all clean

all: $(TARGET)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(BIN_DIR):
	@if not exist "bin\amiga" mkdir "bin\amiga"

$(TARGET): $(AMIGA_OBJECTS) | $(BIN_DIR)
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(AMIGA_OBJECTS)

# Explicit header dependencies keep incremental production builds correct.
$(BUILD_DIR)/main.o: src/main.c src/commands.h src/deficons_backup_args.h src/deficons_backup_amiga.h src/deficons_check_amiga.h src/deficons_console_style.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_import_args.h src/deficons_import_amiga.h src/deficons_requester.h src/deficons_ini.h src/deficons_parser.h src/deficons_types.h src/deficons_workbench.h src/deficons_test.h src/deficons_test_amiga.h src/icon_resolver.h src/icon_resolver_amiga.h src/icon_clone.h src/icon_clone_amiga.h src/icon_mutation.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_backup_amiga.o: src/deficons_backup_amiga.c src/deficons_backup_amiga.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_output_protection.h src/deficons_parser.h src/deficons_version.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_backup_args.o: src/deficons_backup_args.c src/deficons_backup_args.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_output_protection.o: src/deficons_output_protection.c src/deficons_output_protection.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_diagnostics.o: src/deficons_diagnostics.c src/deficons_diagnostics.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_requester.o: src/deficons_requester.c src/deficons_requester.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_database.o: src/deficons_database.c src/deficons_database.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_import_args.o: src/deficons_import_args.c src/deficons_import_args.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_import_amiga.o: src/deficons_import_amiga.c src/deficons_import_amiga.h src/deficons_database.h src/deficons_compatibility.h src/deficons_diagnostics.h src/deficons_output_protection.h src/deficons_ini.h src/deficons_merge.h src/deficons_serializer.h src/deficons_parser.h src/deficons_types.h src/deficons_version.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_resolver.o: src/icon_resolver.c src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_resolver_amiga.o: src/icon_resolver_amiga.c src/icon_resolver_amiga.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_test.o: src/deficons_test.c src/deficons_test.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_test_amiga.o: src/deficons_test_amiga.c src/deficons_test_amiga.h src/deficons_test.h src/icon_resolver_amiga.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_parser.o: src/deficons_parser.c src/deficons_parser.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_serializer.o: src/deficons_serializer.c src/deficons_serializer.h src/deficons_parser.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_ini.o: src/deficons_ini.c src/deficons_ini.h src/deficons_imported_type.h src/deficons_parser.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_compatibility.o: src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_parser.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_workbench.o: src/deficons_workbench.c src/deficons_workbench.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_workbench_amiga.o: src/deficons_workbench_amiga.c src/deficons_workbench.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_merge.o: src/deficons_merge.c src/deficons_merge.h src/deficons_compatibility.h src/deficons_serializer.h src/deficons_imported_type.h src/deficons_parser.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/commands.o: src/commands.c src/commands.h src/deficons_types.h src/deficons_test.h src/icon_resolver.h src/icon_clone.h src/icon_mutation.h src/deficons_version.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_check.o: src/deficons_check.c src/deficons_check.h src/deficons_compatibility.h src/deficons_parser.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/deficons_check_amiga.o: src/deficons_check_amiga.c src/deficons_check_amiga.h src/deficons_check.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_clone.o: src/icon_clone.c src/icon_clone.h src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_mutation.o: src/icon_mutation.c src/icon_mutation.h src/icon_clone.h src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_tooltypes.o: src/icon_tooltypes.c src/icon_tooltypes.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon_clone_amiga.o: src/icon_clone_amiga.c src/icon_clone_amiga.h src/icon_clone.h src/icon_mutation.h src/icon_resolver.h src/deficons_diagnostics.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

clean:
	@if exist "build\DefIconsCLI" del /Q "build\DefIconsCLI"
	@if exist "bin\amiga\DefIconsCLI" del /Q "bin\amiga\DefIconsCLI"
	@for %%F in ($(subst /,\,$(AMIGA_OBJECTS))) do @if exist "%%F" del /Q "%%F"

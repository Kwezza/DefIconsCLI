ifneq ($(strip $(VBCC)),)
CC = $(VBCC)/bin/vc
else
CC = vc
endif
.DEFAULT_GOAL := all
HOST_CC = gcc
CPU ?= 68000

BUILD_DIR = build
TARGET = $(BUILD_DIR)/DefIconsCLI
HOST_TEST = tests/test_parser.exe
HOST_RESOLVER_TEST = tests/test_icon_resolver.exe
HOST_CLONE_TEST = tests/test_icon_clone.exe
HOST_MUTATION_TEST = tests/test_icon_mutation.exe
HOST_TOOLTYPES_TEST = tests/test_icon_tooltypes.exe
HOST_SERIALIZER_TEST = tests/test_serializer.exe
HOST_INI_TEST = tests/test_ini.exe
HOST_INI_MERGE_TEST = tests/test_ini_merge.exe
HOST_JSON_TEST = tests/test_json.exe
HOST_JSON_IMPORT_TEST = tests/test_json_import.exe
HOST_MERGE_TEST = tests/test_merge.exe
HOST_IMPORT_ARGS_TEST = tests/test_import_args.exe
HOST_COMPAT_TEST = tests/test_format_compatibility.exe
HOST_RULE_LENGTH_TEST = tests/test_rule_lengths.exe
HOST_EDITOR_COMPAT_TEST = tests/test_compatibility.exe
HOST_DATABASE_SEARCH_TEST = tests/test_database_search.exe
HOST_CHECK_TEST = tests/test_check.exe
HOST_WORKBENCH_TEST = tests/test_workbench.exe
HOST_DEFICONS_TEST = tests/test_deficons_test.exe
HOST_BACKUP_ARGS_TEST = tests/test_backup_args.exe
HOST_BACKUP_RESTORE_TEST = tests/test_backup_restore.exe
HOST_IMPORT_OUTPUT_PROTECTION_TEST = tests/test_import_output_protection.exe
HOST_JSON_EXPORTER = build/deficons_export_json.exe
HOST_JSON_VALIDATOR = build/deficons_validate_json.exe
HOST_MERGE_UTILITY = build/deficons_merge_json.exe
HOST_INI_EXPORTER = build/deficons_export_ini.exe
HOST_INI_VALIDATOR = build/deficons_validate_ini.exe
HOST_INI_MERGE_UTILITY = build/deficons_merge_ini.exe
NATIVE_DIAGNOSTIC_DIR = build/native-diagnostics
NATIVE_DIAGNOSTIC_PROGRAMS = \
	$(NATIVE_DIAGNOSTIC_DIR)/TestEmpty \
	$(NATIVE_DIAGNOSTIC_DIR)/TestAlloc \
	$(NATIVE_DIAGNOSTIC_DIR)/TestRead \
	$(NATIVE_DIAGNOSTIC_DIR)/TestWrite \
	$(NATIVE_DIAGNOSTIC_DIR)/TestCompare \
	$(NATIVE_DIAGNOSTIC_DIR)/TestVerify \
	$(NATIVE_DIAGNOSTIC_DIR)/TestCopy \
	$(NATIVE_DIAGNOSTIC_DIR)/TestFileOps \
	$(NATIVE_DIAGNOSTIC_DIR)/TestParser

AMIGA_CFLAGS = +aos68k -c99 -cpu=$(CPU) -O2 -size -Isrc
AMIGA_LDFLAGS = +aos68k -cpu=$(CPU) -O2 -size -final -lamiga -lauto
HOST_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Isrc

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

.PHONY: all clean test test-recognition-fixtures test-backup-restore test-import-output-protection test-native-diagnostics test-ini test-json test-json-import test-merge test-sample prepare-68000-test-fixtures test-icon-format-manifest test-icon-format-native-results test-amiga-clone test-amiga-icon-formats test-amiga-serializer test-amiga-ini test-amiga-json test-amiga-json-import test-amiga-merge analyze-amiga-regression

$(BUILD_DIR)/deficons_import_amiga_direct_test.o: src/deficons_import_amiga.c src/deficons_import_amiga.h tests/native_dos/native_direct_paths.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_DIRECT_NATIVE_TEST -Itests/native_dos -c $< -o $@

$(BUILD_DIR)/deficons_backup_amiga_direct_test.o: src/deficons_backup_amiga.c src/deficons_backup_amiga.h tests/native_dos/native_direct_paths.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_DIRECT_NATIVE_TEST -Itests/native_dos -c $< -o $@

$(BUILD_DIR)/test_direct_database: tests/native/test_direct_database.c $(BUILD_DIR)/deficons_import_amiga_direct_test.o $(BUILD_DIR)/deficons_backup_amiga_direct_test.o $(BUILD_DIR)/native_dos_faults.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_ini.o $(BUILD_DIR)/deficons_merge.o $(BUILD_DIR)/deficons_compatibility.o $(BUILD_DIR)/deficons_serializer.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/deficons_diagnostics.o | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native_dos -c $< -o $(BUILD_DIR)/test_direct_database.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_direct_database.o $(BUILD_DIR)/deficons_import_amiga_direct_test.o $(BUILD_DIR)/deficons_backup_amiga_direct_test.o $(BUILD_DIR)/native_dos_faults.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_ini.o $(BUILD_DIR)/deficons_merge.o $(BUILD_DIR)/deficons_compatibility.o $(BUILD_DIR)/deficons_serializer.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/deficons_diagnostics.o

test-amiga-direct-database: $(BUILD_DIR)/test_direct_database

$(BUILD_DIR)/test_requester_suppression: tests/native/test_requester_suppression.c $(BUILD_DIR)/deficons_requester.o | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $(BUILD_DIR)/test_requester_suppression.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_requester_suppression.o $(BUILD_DIR)/deficons_requester.o

test-amiga-requester-suppression: $(BUILD_DIR)/test_requester_suppression

all: $(TARGET)

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(NATIVE_DIAGNOSTIC_DIR):
	@if not exist "$(NATIVE_DIAGNOSTIC_DIR)" mkdir "$(NATIVE_DIAGNOSTIC_DIR)"

$(BUILD_DIR)/diagnostic_common.o: tests/native/diagnostics/diagnostic_common.c tests/native/diagnostics/diagnostic_common.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $@

$(BUILD_DIR)/deficons_backup_amiga_diagnostic.o: src/deficons_backup_amiga.c src/deficons_backup_amiga.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_output_protection.h src/deficons_parser.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_NATIVE_DIAGNOSTICS -c $< -o $@

$(NATIVE_DIAGNOSTIC_DIR)/TestEmpty: tests/native/diagnostics/test_empty.c | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $(BUILD_DIR)/test_empty.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_empty.o

$(NATIVE_DIAGNOSTIC_DIR)/TestAlloc: tests/native/diagnostics/test_alloc.c $(BUILD_DIR)/diagnostic_common.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_alloc.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_alloc.o $(BUILD_DIR)/diagnostic_common.o

$(NATIVE_DIAGNOSTIC_DIR)/TestRead: tests/native/diagnostics/test_read.c $(BUILD_DIR)/diagnostic_common.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_read.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_read.o $(BUILD_DIR)/diagnostic_common.o

$(NATIVE_DIAGNOSTIC_DIR)/TestWrite: tests/native/diagnostics/test_write.c $(BUILD_DIR)/diagnostic_common.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_write.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_write.o $(BUILD_DIR)/diagnostic_common.o

$(NATIVE_DIAGNOSTIC_DIR)/TestCompare: tests/native/diagnostics/test_compare.c $(BUILD_DIR)/diagnostic_common.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_compare.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_compare.o $(BUILD_DIR)/diagnostic_common.o

$(NATIVE_DIAGNOSTIC_DIR)/TestVerify: tests/native/diagnostics/test_verify.c $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_backup_amiga_diagnostic.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/deficons_diagnostics.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_verify.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_verify.o $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_backup_amiga_diagnostic.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/deficons_diagnostics.o

$(NATIVE_DIAGNOSTIC_DIR)/TestCopy: tests/native/diagnostics/test_copy.c $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_backup_amiga_diagnostic.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/deficons_diagnostics.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_copy.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_copy.o $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_backup_amiga_diagnostic.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_parser.o $(BUILD_DIR)/deficons_diagnostics.o

$(NATIVE_DIAGNOSTIC_DIR)/TestFileOps: tests/native/diagnostics/test_fileops.c $(BUILD_DIR)/diagnostic_common.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_fileops.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_fileops.o $(BUILD_DIR)/diagnostic_common.o

$(NATIVE_DIAGNOSTIC_DIR)/TestParser: tests/native/diagnostics/test_parser.c $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_parser.o | $(NATIVE_DIAGNOSTIC_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native/diagnostics -c $< -o $(BUILD_DIR)/test_parser.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_parser.o $(BUILD_DIR)/diagnostic_common.o $(BUILD_DIR)/deficons_parser.o

$(BUILD_DIR)/test_external_link_icon_write: tests/native/test_external_link_icon_write.c | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $(BUILD_DIR)/test_external_link_icon_write.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_external_link_icon_write.o

$(BUILD_DIR)/test_external_link_transaction: tests/native/test_external_link_transaction.c $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $(BUILD_DIR)/test_external_link_transaction.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_external_link_transaction.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o

$(BUILD_DIR)/test_save_matrix: tests/native/test_save_matrix.c $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $(BUILD_DIR)/test_save_matrix.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_save_matrix.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o

$(BUILD_DIR)/test_icon_transaction_faults: tests/native/test_icon_transaction_faults.c $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_ICON_NATIVE_FAULT_TEST -c src/icon_clone_amiga.c -o $(BUILD_DIR)/icon_clone_amiga_fault.o
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_ICON_NATIVE_FAULT_TEST -c $< -o $(BUILD_DIR)/test_icon_transaction_faults.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(BUILD_DIR)/test_icon_transaction_faults.o $(BUILD_DIR)/icon_clone_amiga_fault.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o

test-amiga-icon-transaction-faults: $(BUILD_DIR)/test_icon_transaction_faults

test-native-diagnostics: $(NATIVE_DIAGNOSTIC_PROGRAMS) $(BUILD_DIR)/test_backup_restore_amiga

$(TARGET): $(AMIGA_OBJECTS)
	$(CC) $(AMIGA_LDFLAGS) -o $@ $(AMIGA_OBJECTS)

$(BUILD_DIR)/DefIconsCLI_native_mutation_test: $(BUILD_DIR)/main_native_mutation_test.o $(filter-out $(BUILD_DIR)/main.o,$(AMIGA_OBJECTS))
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

$(BUILD_DIR)/main.o: src/main.c src/commands.h src/deficons_backup_args.h src/deficons_backup_amiga.h src/deficons_check_amiga.h src/deficons_console_style.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_import_args.h src/deficons_import_amiga.h src/deficons_requester.h src/deficons_ini.h src/deficons_parser.h src/deficons_types.h src/deficons_workbench.h src/deficons_test.h src/deficons_test_amiga.h src/icon_resolver.h src/icon_resolver_amiga.h src/icon_clone.h src/icon_clone_amiga.h src/icon_mutation.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/main_native_mutation_test.o: src/main.c src/commands.h src/deficons_backup_args.h src/deficons_backup_amiga.h src/deficons_check_amiga.h src/deficons_console_style.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_import_args.h src/deficons_import_amiga.h src/deficons_requester.h src/deficons_ini.h src/deficons_parser.h src/deficons_types.h src/deficons_workbench.h src/deficons_test.h src/deficons_test_amiga.h src/icon_resolver.h src/icon_resolver_amiga.h src/icon_clone.h src/icon_clone_amiga.h src/icon_mutation.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_NATIVE_MUTATION_TEST -c $< -o $@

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

$(HOST_TOOLTYPES_TEST): tests/test_icon_tooltypes.c src/icon_tooltypes.c src/icon_tooltypes.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_tooltypes.c src/icon_tooltypes.c

$(BUILD_DIR)/icon_clone_amiga.o: src/icon_clone_amiga.c src/icon_clone_amiga.h src/icon_clone.h src/icon_mutation.h src/icon_resolver.h src/deficons_diagnostics.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_icon_clone_amiga.o: tests/test_icon_clone_amiga.c src/icon_clone_amiga.h src/icon_clone.h src/icon_mutation.h src/icon_resolver.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_icon_clone_amiga: $(BUILD_DIR)/test_icon_clone_amiga.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

test-amiga-clone: $(BUILD_DIR)/test_icon_clone_amiga

$(BUILD_DIR)/deficons_backup_amiga_native.o: src/deficons_backup_amiga.c src/deficons_backup_amiga.h src/deficons_database.h src/deficons_diagnostics.h src/deficons_output_protection.h src/deficons_parser.h tests/native_dos/native_dos_faults.h tests/native_dos/native_backup_paths.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_BACKUP_NATIVE_TEST -Itests/native_dos -c $< -o $@

$(BUILD_DIR)/native_dos_faults.o: tests/native_dos/native_dos_faults.c tests/native_dos/native_dos_faults.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -Itests/native_dos -c $< -o $@

$(BUILD_DIR)/test_backup_restore_amiga.o: tests/test_backup_restore_amiga.c tests/native_dos/native_dos_faults.h src/deficons_backup_amiga.h | $(BUILD_DIR)
	$(CC) $(AMIGA_CFLAGS) -DDEFICONS_BACKUP_NATIVE_TEST -Itests/native_dos -c $< -o $@

$(BUILD_DIR)/test_backup_restore_amiga: $(BUILD_DIR)/test_backup_restore_amiga.o $(BUILD_DIR)/native_dos_faults.o $(BUILD_DIR)/deficons_backup_amiga_native.o $(BUILD_DIR)/deficons_output_protection.o $(BUILD_DIR)/deficons_database.o $(BUILD_DIR)/deficons_parser.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

test-amiga-backup-restore: $(BUILD_DIR)/test_backup_restore_amiga

$(BUILD_DIR)/test_icon_formats_amiga: $(BUILD_DIR)/test_icon_clone_amiga.o $(BUILD_DIR)/icon_clone_amiga.o $(BUILD_DIR)/icon_clone.o $(BUILD_DIR)/icon_mutation.o $(BUILD_DIR)/icon_tooltypes.o $(BUILD_DIR)/icon_resolver.o $(BUILD_DIR)/icon_resolver_amiga.o $(BUILD_DIR)/deficons_diagnostics.o
	$(CC) $(AMIGA_LDFLAGS) -o $@ $^

test-amiga-icon-formats: $(BUILD_DIR)/test_icon_formats_amiga

test-icon-format-manifest:
	python tests\inspect_icon_formats.py --icons TestsIcons\test-icons --manifest test-output\icon-format-manifest.json

test-icon-format-native-results:
	python tests\compare_icon_results.py --results test-output\priority4-native-icons --report test-output\priority4-native-icon-comparison.json

test-amiga-serializer: $(BUILD_DIR)/deficons_serializer.o

test-amiga-ini: $(BUILD_DIR)/deficons_ini.o

test-amiga-json: $(HOST_JSON_TEST)

test-amiga-json-import: $(HOST_JSON_IMPORT_TEST)

test-amiga-merge: $(BUILD_DIR)/deficons_merge.o

analyze-amiga-regression:
	@if "$(RUN)"=="" (echo Set RUN to a completed test-output/amiga-68000 run directory.& exit /b 1)
	python tests\analyze_amiga_regression.py "$(RUN)" --binary build\DefIconsCLI --report "$(RUN)\analysis.json"

$(HOST_TEST): tests/test_parser.c src/deficons_parser.c src/deficons_parser.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_parser.c src/deficons_parser.c

$(HOST_RESOLVER_TEST): tests/test_icon_resolver.c src/commands.c src/commands.h src/deficons_check.c src/deficons_check.h src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_parser.c src/deficons_parser.h src/icon_clone.c src/icon_clone.h src/icon_mutation.c src/icon_mutation.h src/icon_resolver.c src/icon_resolver.h src/deficons_types.h src/deficons_test.c src/deficons_test.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_resolver.c src/commands.c src/deficons_check.c src/deficons_compatibility.c src/deficons_parser.c src/icon_clone.c src/icon_mutation.c src/icon_tooltypes.c src/icon_resolver.c src/deficons_test.c src/deficons_diagnostics.c

$(HOST_CLONE_TEST): tests/test_icon_clone.c src/icon_clone.c src/icon_clone.h src/icon_resolver.c src/icon_resolver.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_clone.c src/icon_clone.c src/icon_resolver.c

$(HOST_MUTATION_TEST): tests/test_icon_mutation.c src/icon_mutation.c src/icon_mutation.h src/icon_resolver.c src/icon_resolver.h src/icon_clone.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_icon_mutation.c src/icon_mutation.c src/icon_resolver.c

$(HOST_SERIALIZER_TEST): tests/test_serializer.c src/deficons_parser.c src/deficons_parser.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_serializer.c src/deficons_parser.c src/deficons_serializer.c

$(HOST_INI_TEST): tests/test_ini.c src/deficons_ini.c src/deficons_ini.h src/deficons_parser.c src/deficons_parser.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -DDEFICONS_INI_TEST_ALLOC -o $@ tests/test_ini.c src/deficons_ini.c src/deficons_parser.c src/deficons_serializer.c

$(HOST_INI_MERGE_TEST): tests/test_ini_merge.c src/deficons_ini.c src/deficons_ini.h src/deficons_merge.c src/deficons_merge.h src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_ini_merge.c src/deficons_ini.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c

$(HOST_INI_EXPORTER): src/deficons_export_ini.c src/deficons_ini.c src/deficons_ini.h src/deficons_parser.c src/icon_resolver.c | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_export_ini.c src/deficons_ini.c src/deficons_parser.c src/icon_resolver.c

$(HOST_INI_VALIDATOR): src/deficons_validate_ini.c src/deficons_ini.c src/deficons_ini.h src/deficons_parser.c src/deficons_parser.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_validate_ini.c src/deficons_ini.c src/deficons_parser.c

$(HOST_INI_MERGE_UTILITY): src/deficons_merge_ini.c src/deficons_ini.c src/deficons_ini.h src/deficons_merge.c src/deficons_merge.h src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_merge_ini.c src/deficons_ini.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c

$(HOST_JSON_TEST): tests/test_json.c src/deficons_json.c src/deficons_json.h src/deficons_parser.c src/deficons_parser.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_json.c src/deficons_json.c src/deficons_parser.c src/deficons_serializer.c

$(HOST_JSON_EXPORTER): src/deficons_export_json.c src/deficons_json.c src/deficons_json.h src/deficons_parser.c src/deficons_parser.h src/icon_resolver.c src/icon_resolver.h src/deficons_types.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_export_json.c src/deficons_json.c src/deficons_parser.c src/icon_resolver.c

$(HOST_JSON_IMPORT_TEST): tests/test_json_import.c src/deficons_json_import.c src/deficons_json_import.h src/deficons_json.c src/deficons_json.h src/deficons_parser.c src/deficons_parser.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_json_import.c src/deficons_json_import.c src/deficons_json.c src/deficons_parser.c src/deficons_serializer.c

$(HOST_MERGE_TEST): tests/test_merge.c src/deficons_merge.c src/deficons_merge.h src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_ini.c src/deficons_ini.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_parser.c src/deficons_parser.h src/icon_resolver.c src/icon_resolver.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_merge.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_ini.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c

$(HOST_IMPORT_ARGS_TEST): tests/test_import_args.c src/deficons_import_args.c src/deficons_import_args.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_import_args.c src/deficons_import_args.c

$(HOST_COMPAT_TEST): tests/test_format_compatibility.c src/deficons_parser.c src/deficons_parser.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_format_compatibility.c src/deficons_parser.c src/deficons_serializer.c

$(HOST_RULE_LENGTH_TEST): tests/test_rule_lengths.c
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_rule_lengths.c

$(HOST_EDITOR_COMPAT_TEST): tests/test_compatibility.c src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_parser.c src/deficons_parser.h src/deficons_types.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_compatibility.c src/deficons_compatibility.c src/deficons_parser.c

$(HOST_DATABASE_SEARCH_TEST): tests/test_database_search.c src/deficons_database.c src/deficons_database.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_database_search.c src/deficons_database.c

$(HOST_CHECK_TEST): tests/test_check.c src/commands.c src/commands.h src/deficons_check.c src/deficons_check.h src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_parser.c src/deficons_parser.h src/icon_resolver.c src/icon_resolver.h src/icon_clone.c src/icon_clone.h src/icon_mutation.c src/icon_mutation.h src/deficons_types.h src/deficons_test.c src/deficons_test.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_check.c src/commands.c src/deficons_check.c src/deficons_compatibility.c src/deficons_parser.c src/icon_resolver.c src/icon_clone.c src/icon_mutation.c src/icon_tooltypes.c src/deficons_test.c src/deficons_diagnostics.c

$(HOST_WORKBENCH_TEST): tests/test_workbench.c src/deficons_workbench.c src/deficons_workbench.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_workbench.c src/deficons_workbench.c

$(HOST_DEFICONS_TEST): tests/test_deficons_test.c src/deficons_test.c src/deficons_test.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_deficons_test.c src/deficons_test.c

$(HOST_BACKUP_ARGS_TEST): tests/test_backup_args.c src/deficons_backup_args.c src/deficons_backup_args.h
	$(HOST_CC) $(HOST_CFLAGS) -o $@ tests/test_backup_args.c src/deficons_backup_args.c

$(HOST_BACKUP_RESTORE_TEST): tests/test_backup_restore.c tests/host_dos/host_dos_backend.c tests/host_dos/host_dos_backend.h src/deficons_backup_amiga.c src/deficons_backup_amiga.h src/deficons_output_protection.c src/deficons_output_protection.h src/deficons_database.c src/deficons_parser.c
	$(HOST_CC) $(HOST_CFLAGS) -Itests/host_dos -o $@ tests/test_backup_restore.c tests/host_dos/host_dos_backend.c src/deficons_output_protection.c src/deficons_backup_amiga.c src/deficons_database.c src/deficons_parser.c

test-backup-restore: $(HOST_BACKUP_RESTORE_TEST)
	$(HOST_BACKUP_RESTORE_TEST) tests\DefIconsSetting tests\fixtures\68000\deficons-125-flac-corrected.prefs

$(HOST_IMPORT_OUTPUT_PROTECTION_TEST): tests/test_import_output_protection.c tests/host_dos/host_dos_backend.c tests/host_dos/host_dos_backend.h src/deficons_import_amiga.c src/deficons_import_amiga.h src/deficons_backup_amiga.c src/deficons_backup_amiga.h src/deficons_output_protection.c src/deficons_output_protection.h src/deficons_database.c src/deficons_ini.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c
	$(HOST_CC) $(HOST_CFLAGS) -Wno-discarded-qualifiers -Itests/host_dos -o $@ tests/test_import_output_protection.c tests/host_dos/host_dos_backend.c src/deficons_import_amiga.c src/deficons_backup_amiga.c src/deficons_output_protection.c src/deficons_database.c src/deficons_ini.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c

test-import-output-protection: $(HOST_IMPORT_OUTPUT_PROTECTION_TEST)
	$(HOST_IMPORT_OUTPUT_PROTECTION_TEST) tests\DefIconsSetting tests\fixtures\flac.ini tests\fixtures\68000\deficons-125-flac-corrected.prefs

$(HOST_JSON_VALIDATOR): src/deficons_validate_json.c src/deficons_json_import.c src/deficons_json_import.h src/deficons_types.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_validate_json.c src/deficons_json_import.c

$(HOST_MERGE_UTILITY): src/deficons_merge_json.c src/deficons_merge.c src/deficons_merge.h src/deficons_compatibility.c src/deficons_compatibility.h src/deficons_json_import.c src/deficons_json_import.h src/deficons_serializer.c src/deficons_serializer.h src/deficons_parser.c src/deficons_parser.h src/icon_resolver.c src/icon_resolver.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ src/deficons_merge_json.c src/deficons_merge.c src/deficons_compatibility.c src/deficons_json_import.c src/deficons_serializer.c src/deficons_parser.c src/icon_resolver.c

test-json: $(HOST_JSON_TEST) $(HOST_JSON_EXPORTER)
	$(HOST_JSON_TEST) tests\DefIconsSetting
	$(HOST_JSON_EXPORTER) tests\DefIconsSetting test-output\deficons.json --overwrite
	python tests\test_json.py $(HOST_JSON_EXPORTER) tests\DefIconsSetting

test-ini: $(HOST_INI_TEST) $(HOST_INI_MERGE_TEST) $(HOST_INI_EXPORTER) $(HOST_INI_VALIDATOR)
	$(HOST_INI_TEST) tests\DefIconsSetting
	$(HOST_INI_MERGE_TEST) tests\DefIconsSetting tests\fixtures\flac.ini tests\fixtures\flac-corrected.ini
	$(HOST_INI_EXPORTER) tests\DefIconsSetting test-output\deficons.ini --overwrite
	$(HOST_INI_EXPORTER) tests\DefIconsSetting test-output\mp3.ini TYPE=mp3 --overwrite
	$(HOST_INI_VALIDATOR) --show-hex test-output\mp3.ini

test-json-import: $(HOST_JSON_IMPORT_TEST) $(HOST_JSON_VALIDATOR) $(HOST_JSON_EXPORTER)
	$(HOST_JSON_IMPORT_TEST) tests\fixtures\flac.json tests\DefIconsSetting
	python tests\test_json_import.py $(HOST_JSON_VALIDATOR) $(HOST_JSON_EXPORTER) tests\DefIconsSetting
	$(HOST_JSON_VALIDATOR) tests\fixtures\flac-corrected.json

test-merge: $(HOST_MERGE_TEST)
	$(HOST_MERGE_TEST) tests\DefIconsSetting tests\fixtures\flac.ini

# Runtime exports omit the new fixture suite. Keep the original host tests available there.
test: $(if $(wildcard tests/verify_recognition_fixtures.py),test-recognition-fixtures) $(HOST_TEST) $(HOST_RESOLVER_TEST) $(HOST_CLONE_TEST) $(HOST_MUTATION_TEST) $(HOST_TOOLTYPES_TEST) $(HOST_SERIALIZER_TEST) $(HOST_INI_TEST) $(HOST_INI_MERGE_TEST) $(HOST_INI_EXPORTER) $(HOST_INI_VALIDATOR) $(HOST_MERGE_TEST) $(HOST_IMPORT_ARGS_TEST) $(HOST_COMPAT_TEST) $(HOST_RULE_LENGTH_TEST) $(HOST_EDITOR_COMPAT_TEST) $(HOST_DATABASE_SEARCH_TEST) $(HOST_CHECK_TEST) $(HOST_WORKBENCH_TEST) $(HOST_DEFICONS_TEST) $(HOST_BACKUP_ARGS_TEST) $(HOST_BACKUP_RESTORE_TEST) $(HOST_IMPORT_OUTPUT_PROTECTION_TEST)
	$(HOST_CHECK_TEST) tests\DefIconsSetting
	$(HOST_WORKBENCH_TEST)
	$(HOST_DEFICONS_TEST)
	$(HOST_IMPORT_ARGS_TEST)
	$(HOST_BACKUP_ARGS_TEST)
	$(HOST_BACKUP_RESTORE_TEST) tests\DefIconsSetting tests\fixtures\68000\deficons-125-flac-corrected.prefs
	$(HOST_IMPORT_OUTPUT_PROTECTION_TEST) tests\DefIconsSetting tests\fixtures\flac.ini tests\fixtures\68000\deficons-125-flac-corrected.prefs
	$(HOST_TEST)
	$(HOST_COMPAT_TEST)
	$(HOST_RULE_LENGTH_TEST)
	$(HOST_EDITOR_COMPAT_TEST)
	$(HOST_DATABASE_SEARCH_TEST)
	$(HOST_RESOLVER_TEST)
	$(HOST_CLONE_TEST)
	$(HOST_MUTATION_TEST)
	$(HOST_TOOLTYPES_TEST)
	$(HOST_SERIALIZER_TEST) tests\DefIconsSetting
	$(HOST_INI_TEST) tests\DefIconsSetting
	$(HOST_INI_MERGE_TEST) tests\DefIconsSetting tests\fixtures\flac.ini tests\fixtures\flac-corrected.ini
	$(HOST_INI_EXPORTER) tests\DefIconsSetting test-output\deficons.ini --overwrite
	$(HOST_INI_EXPORTER) tests\DefIconsSetting test-output\mp3.ini TYPE=mp3 --overwrite
	$(HOST_INI_VALIDATOR) --show-hex test-output\mp3.ini
	$(HOST_MERGE_TEST) tests\DefIconsSetting tests\fixtures\flac.ini

test-recognition-fixtures: $(HOST_INI_EXPORTER)
	python -B tests/verify_recognition_fixtures.py --exporter $(HOST_INI_EXPORTER)

prepare-68000-test-fixtures: $(HOST_INI_MERGE_UTILITY)
	python tests\prepare_68000_fixtures.py $(HOST_INI_MERGE_UTILITY) tests\DefIconsSetting tests\fixtures\flac.ini tests\fixtures\flac-corrected.ini tests\fixtures\68000

test-sample: $(HOST_TEST)
	@if "$(SAMPLE)"=="" (echo Set SAMPLE to an archived deficons.prefs path.& exit /b 1)
	$(HOST_TEST) --sample "$(SAMPLE)"

clean:
	@if exist "build\DefIconsCLI" del /Q "build\DefIconsCLI"
	@if exist "build\deficons_compatibility.check.o" del /Q "build\deficons_compatibility.check.o"
	@if exist "build\test_icon_clone_amiga" del /Q "build\test_icon_clone_amiga"
	@if exist "build\test_icon_formats_amiga" del /Q "build\test_icon_formats_amiga"
	@if exist "build\*.o" del /Q "build\*.o"
	@if exist "tests\test_parser.exe" del /Q "tests\test_parser.exe"
	@if exist "tests\test_icon_resolver.exe" del /Q "tests\test_icon_resolver.exe"
	@if exist "tests\test_icon_clone.exe" del /Q "tests\test_icon_clone.exe"
	@if exist "tests\test_icon_mutation.exe" del /Q "tests\test_icon_mutation.exe"
	@if exist "tests\test_serializer.exe" del /Q "tests\test_serializer.exe"
	@if exist "tests\test_ini.exe" del /Q "tests\test_ini.exe"
	@if exist "tests\test_ini_merge.exe" del /Q "tests\test_ini_merge.exe"
	@if exist "build\deficons_export_ini.exe" del /Q "build\deficons_export_ini.exe"
	@if exist "build\deficons_validate_ini.exe" del /Q "build\deficons_validate_ini.exe"
	@if exist "build\deficons_merge_ini.exe" del /Q "build\deficons_merge_ini.exe"
	@if exist "tests\test_json.exe" del /Q "tests\test_json.exe"
	@if exist "tests\test_json_import.exe" del /Q "tests\test_json_import.exe"
	@if exist "tests\test_merge.exe" del /Q "tests\test_merge.exe"
	@if exist "tests\test_import_args.exe" del /Q "tests\test_import_args.exe"
	@if exist "tests\test_format_compatibility.exe" del /Q "tests\test_format_compatibility.exe"
	@if exist "tests\test_rule_lengths.exe" del /Q "tests\test_rule_lengths.exe"
	@if exist "tests\test_compatibility.exe" del /Q "tests\test_compatibility.exe"
	@if exist "tests\test_database_search.exe" del /Q "tests\test_database_search.exe"
	@if exist "tests\test_check.exe" del /Q "tests\test_check.exe"
	@if exist "tests\test_workbench.exe" del /Q "tests\test_workbench.exe"
	@if exist "tests\test_deficons_test.exe" del /Q "tests\test_deficons_test.exe"
	@if exist "tests\test_backup_args.exe" del /Q "tests\test_backup_args.exe"
	@if exist "tests\test_backup_restore.exe" del /Q "tests\test_backup_restore.exe"
	@if exist "tests\test_import_output_protection.exe" del /Q "tests\test_import_output_protection.exe"
	@if exist "$(NATIVE_DIAGNOSTIC_DIR)" rd /S /Q "$(NATIVE_DIAGNOSTIC_DIR)"
	@if exist "build\deficons_export_json.exe" del /Q "build\deficons_export_json.exe"
	@if exist "build\deficons_validate_json.exe" del /Q "build\deficons_validate_json.exe"
	@if exist "build\deficons_merge_json.exe" del /Q "build\deficons_merge_json.exe"

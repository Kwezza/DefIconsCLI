# DefIconsCLI INI implementation report

**Historical milestone report:** Native validation below describes this
particular 24 November build and session. Later partial INI workflow evidence
is tracked separately in [project status](PROJECT_STATUS.md); it does not
retroactively change this report's results.

Date: 24 November 2026  
Target: Motorola 68000, VBCC 2022-04-28 toolchain, production `-O2 -size`
settings.

## Outcome

`main` now uses DefIcons INI version 1 for recognition-definition exchange.
The preserved `JSON` branch remains the historical JSON implementation.
The final production 68000 executable contains neither the JSON exporter nor
the JSON importer.

Host regression gates passed, including byte-for-byte reconstruction of all
124 archived recognition definitions, exhaustive merge/replace/delete
behavior, and a clean production build. Native Amiga validation is explicitly
blocked: the sole status attempt could not reach the saved Amigent endpoint,
so the WinUAE identity was not confirmed and no native command was run.

## Architectural decisions

- One purpose-built, line-oriented parser replaces the JSON grammar.
- A portable import document contains exactly one `[Type]` and one `[Rules]`
  section.
- Full-database export uses repeated indexed `[Type]` sections and is
  deliberately export-only; no bulk-import operation was added.
- Each operand has one authoritative representation. MATCH/SEARCH use
  readable signed lengths and lossless hex bytes rather than duplicate raw and
  decoded fields.
- Fixed 32-bit operands remain raw unsigned decimal values because their
  evaluator signedness is not fully resolved.
- INI import reconstructs the same `DeficonsImportedType` binary record used
  by the existing merge engine.
- Existing binary action validation, type/parent resolution, positioning,
  replacement, editor compatibility, serializer, output protection,
  temporary staging, readback, and alias guards remain authoritative.
- `Scope=Type` is directly importable; `Scope=Database` is an ordered export
  for inspection and extraction.

## Final syntax

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=flac
Parent=sound

[Rules]
Rule1=MATCH,0,4,664C6143
Rule2=OR
Rule3=NAMEPATTERN,"#?.flac"
Rule4=END
```

All supported opcodes are represented:

| Opcode | Action | INI operands |
|---:|---|---|
| 0 | `END` | none |
| 1 | `MATCH` | offset, signed length, hex bytes |
| 2 | `SEARCH` | signed length, hex bytes |
| 3 | `SEARCHSKIPSPACES` | signed length, hex bytes |
| 4 | `FILESIZE` | unsigned raw 32-bit decimal |
| 5 | `NAMEPATTERN` | quoted byte string |
| 6 | `PROTECTION` | mask, value |
| 7 | `OR` | none |
| 8 | `ISASCII` | none |
| 20 | `MACROCLASS` | none |

The complete grammar, limits, validation rules, and full-database form are in
`DEFICONS_INI_SPECIFICATION.md`.

## Production link and files

### Added

- `src/deficons_ini.c` and `src/deficons_ini.h`: portable strict INI import
  and streaming export.
- `src/deficons_imported_type.h`: format-independent imported-record boundary
  shared by INI and historical JSON-host tests.
- `src/deficons_export_ini.c`, `src/deficons_validate_ini.c`, and
  `src/deficons_merge_ini.c`: host integration utilities.
- `tests/test_ini.c` and `tests/test_ini_merge.c`.
- `tests/fixtures/flac.ini` and
  `tests/fixtures/flac-corrected.ini`.
- `docs/DEFICONS_INI_SPECIFICATION.md`.
- `docs/AI_AGENT_GUIDE.md`.
- Raw baseline and final linker maps under `docs/link-maps/`.

### Changed

- `Makefile` production `AMIGA_OBJECTS` now links `deficons_ini.o` and no JSON
  object.
- `main.c` dispatches `EXPORT INI` and `IMPORT INI`.
- `deficons_import_amiga.c` reads and validates INI before entering the
  unchanged merge/replace/output workflow.
- `deficons_import_args.c` validates `INI` mode and retains all positioning,
  replacement, duplicate, and unknown-argument checks.
- `deficons_merge.c` and `deficons_merge.h` consume the format-independent
  imported type.
- The native regression scripts and fixture generator use INI.
- README, changelog, project status, and 68000 manual test documentation now
  describe INI as the current production format.

### Production objects removed

`deficons_json.o` and `deficons_json_import.o` were removed from the
`AMIGA_OBJECTS` production link.

Historical JSON source files and JSON host tests remain in `main` as reference
material. The JSON implementation remains authoritative on the preserved
`JSON` branch. These files are not linked into the production executable.

## Features retained

- Workbench V47 minimum and process-local UNSAFE behavior.
- ENV, ENVARC, and SYS archive database-selection policy.
- Explicit `DATABASE` no-fallback policy.
- LIST, INFO, CHECK, CLONEICON, SETICON, SETTOOL, and DELETE behavior.
- FIRST, LAST, BEFORE, and AFTER sibling positioning.
- REPLACE for roots and parents, shorter/longer records, descendant
  preservation, spelling preservation, and identical replacement.
- Case-insensitive ambiguity rejection.
- Recognition opcode, hunk, integer, and action-bound checks.
- AmigaOS 3.2 escaped operand-length compatibility policy.
- ENV/ENVARC and physical alias protection.
- Existing-output refusal, temporary staging, reparsing, and readback
  verification.
- Icon backup, rollback, DRYRUN, APPLY, SAVE, and partial-SAVE reporting.

## Deliberately excluded

- JSON in the production executable.
- Bulk INI import.
- Live preference activation or installation.
- Icon/application manifest properties in INI.
- Generic INI-library dependency.
- New recognition opcodes or evaluator semantics.
- Compiler/linker optimization changes.
- A separate Lite executable.

## Host test results

The final clean `make all` completed for CPU 68000 without compiler warnings.
The final `make test` exited 0.

Covered:

- existing parser, serializer, resolver, CHECK, icon clone, icon mutation,
  compatibility, database search, and Workbench guard tests;
- all 124 archived records exported to single-type INI, imported, and compared
  byte-for-byte with parser-owned record bytes;
- exact type and parent preservation;
- all production opcodes 0, 1, 2, 3, 4, 5, 6, 7, 8 and 20;
- signed -128 and 127 boundaries, u16 65535, u32 4294967295, binary and
  zero-byte payloads, and quoted filename patterns;
- LF and CRLF;
- missing, duplicate, unsupported, unknown, overlong, overnumbered,
  out-of-order, malformed and trailing input;
- INI insertion, FIRST/LAST/BEFORE/AFTER behavior, replacement, deletion,
  restoration, and established merge output bytes;
- deterministic full and targeted exports and serializer-equivalent output;
- output callback failures and invalid target indexes.

The exhaustive prior merge scenarios now consume `tests/fixtures/flac.ini`
while continuing to verify the same merge-engine results.

## Lossless round trip

All 124 types in `tests/DefIconsSetting` passed:

- exact raw recognition-record size;
- exact type name and parent;
- exact action order;
- exact opcode and operand bytes;
- exact terminal `END`;
- successful reserialization through the binary DefIcons serializer.

The generated 125-type FLAC database remains 2,776 bytes and has SHA-256:

```text
18C37E02D0A0523259C5BED2ED8A329FE02E687843F6EA3BB2B9CA1A94B3359
```

The corrected replacement remains the established reference database with
SHA-256:

```text
6563255FB822EF51AB62B8D4BCA437D5750E2C015A4ABB138F2A5577A99001F6
```

## Executable measurements

Both builds used the unchanged flags:

```text
compile: +aos68k -c99 -cpu=68000 -O2 -size -Isrc
link:    +aos68k -cpu=68000 -O2 -size -final -lamiga -lauto
```

| Measurement | JSON baseline | INI production | Change |
|---|---:|---:|---:|
| File size | 116,540 B | 110,732 B | -5,808 B (-5.0%) |
| Loaded CODE | 112,144 B | 106,444 B | -5,700 B (-5.1%) |
| DATA | 320 B | 320 B | 0 |
| BSS | 15,152 B | 15,152 B | 0 |
| Direct project objects | 21 | 20 | -1 |

Baseline commit: `b547e72`, SHA-256
`19F0B11F22691AEC67D32AE2A16004E37C43BA2998596A656B8C5BF0FCD6400C`.

Final `main`, SHA-256
`574EF85FA57B133AC7E5D0FB45E1F1FDA5EF274BD4A0EA56CC11C3D0C3641E8A`.

The mapped relink was byte-identical to each measured executable.

| Exchange contribution | Baseline | Final | Change |
|---|---:|---:|---:|
| JSON exporter `deficons_json.c` | 7,484 B | 0 | -7,484 B |
| JSON importer `deficons_json_import.c` | 12,440 B | 0 | -12,440 B |
| INI codec `deficons_ini.c` | 0 | 14,240 B | +14,240 B |
| Combined exchange CODE | 19,924 B | 14,240 B | -5,684 B |

The remaining CODE delta is explained by small command-dispatch, argument
diagnostic and import-driver string/code differences.

Raw evidence:

- `docs/link-maps/json-production-v0.7.0.map`
- `docs/link-maps/ini-production-v0.8.0.map`

## Runtime dependencies

Runtime library selection is unchanged. The link still selects 28 `vc.lib`
members, 3 `amiga.lib` members, and startup. `auto.lib` contributes no member.
The 64-bit integer helpers remain selected because of existing production
printf/formatting paths; this milestone did not remove those dependencies or
change compiler optimization settings.

## Exchange output size

For the archived 124-type database:

| Format | Bytes | SHA-256 |
|---|---:|---|
| Historical JSON | 107,733 | `78090458FA1C866A94D0183E2938681CDBDD098CD061042C65E853AC73D7BB30` |
| INI | 13,616 | `079C40BF1F04094A6CCB004C6C95A4E3347300D455CD6AF3B673CA7FD2421B08` |

INI reduces full-database exchange output by 94,117 bytes, or 87.4%.

## Native validation

Native validation was not performed. Per the documented safety procedure,
the first operation was `amiga_status`. It timed out against the saved
endpoint before returning a machine name, address, or CPU/Kickstart identity.
Because the configured WinUAE target could not be confirmed, no file transfer
or native DefIconsCLI command followed and the physical A600 was not contacted.

The updated 44-test script and INI fixtures are prepared for a later confirmed
WinUAE session. Required remaining native checks are:

- V47 startup guard, LIST/INFO smoke tests;
- single and full INI export with host byte comparison;
- valid and positioned import, replacement, DELETE restoration;
- malformed INI and output-protection rejection;
- CHECK and existing icon-management DRYRUN commands;
- official DefIcons editor Open/Save-As round trip using only disposable
  generated databases.

## Remaining optimization opportunities

- Split production internals into finer linked units or validate a safe
  68k section-GC path; the linker retains whole translation-unit sections.
- Reduce the INI parser's diagnostics and general allocation paths only after
  preserving every explicit failure category.
- Investigate duplicated numeric and action-walking helpers only if measured
  object contribution justifies the complexity.
- Do not remove the runtime preflight record construction, callback tables,
  compatibility checks, or output verification solely for size.

## Known limitations and unresolved issues

- The INI single-definition import is strict and intentionally does not import
  `Scope=Database`.
- Exact evaluator behavior for some negative-length and `FILESIZE` operands
  remains a DefIcons-format question; INI preserves the bytes without adding
  unverified semantics.
- The historical JSON implementation is still present in source and host
  regression tooling, but it is not a production dependency.
- Native AmigaOS 3.2 evidence for INI is blocked until Amigent reports the
  intended WinUAE identity.
- The existing AmigaOS 3.1 crash history remains unresolved and is not made
  supported by the Workbench guard or by this format migration.

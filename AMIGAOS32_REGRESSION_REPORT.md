# AmigaOS 3.2 regression report

**Historical validation:** This report covers the identified 0.7.0 JSON
build and its test environment, not the current INI production implementation.
See [project status](docs/PROJECT_STATUS.md) for current validation boundaries.

Date: 24 November 2026

## Executive summary

**Final assessment: BASELINE VERIFIED**

The clean 0.7.0 production 68000 build matched the previously corrected
baseline exactly. The complete host suite passed. A fresh native AmigaOS 3.2
EXTENDED run completed all 44 automated production-CLI cases with expected
return codes and no incomplete progress markers. The native analyzer validated
all exported JSON, repeated outputs, and known generated-database hashes.

After the Amigent daemon was restored and the target identity was checked
again, the disposable-root mutation harness and all representative icon-format
cases also passed. No failed native production test was observed, and no
installed ENV:, ENVARC:, preferences, recognition rules, startup file, or icon
collection was modified.

## Tested production and build baseline

| Item | Result |
|---|---|
| Version | 0.7.0, reported by native LIST/CHECK output |
| Clean artifact | `test-output\regression-build\DefIconsCLI` |
| Size | 116,540 bytes |
| SHA-256 | `19F0B11F22691AEC67D32AE2A16004E37C43BA2998596A656B8C5BF0FCD6400C` |
| Previous corrected baseline | Same checksum |
| Existing `build\DefIconsCLI` | Same checksum |
| Compiler | VBCC `aos68k` |
| Compile options | `+aos68k -c99 -cpu=68000 -O2 -size -Isrc` |
| Link options | `+aos68k -cpu=68000 -O2 -size -final -lamiga -lauto` |

The checksum match does not depend on overwriting production sources or
changing build behavior to force a result; the clean custom-build directory
was compiled from the current worktree.

## Native test environment

The successful pre-run `amiga_status` identified:

| Item | Verified value |
|---|---|
| Machine | WinUAE |
| Endpoint | `127.0.0.1` |
| Operating system | AmigaOS 3.2 |
| Kickstart | 47.111 |
| Workbench runtime | 47.5 |
| `workbench.library` | 47.42 |
| `icon.library` | 47.5 |
| `dos.library` | 47.30, verified from the loaded library inventory |
| Exec version | 47.10 |
| CPU | 68030 |
| FPU | 68882 |
| Chip memory | 2,080,768 bytes total; 2,056,104 bytes initially free |
| Fast memory | 268,435,456 bytes total; 261,902,272 bytes initially free |

The guest script additionally recorded `Kickstart 47.111, Workbench 47.5`,
`workbench.library 47.42`, `icon.library 47.5`, and the mounted disk table.
Its attempted DOS-library and Shell file probes used unavailable pathname
forms and returned `object not found`. After reconnecting, `dos.library` 47.30
was verified from the loaded-library inventory, while the Shell-file probe was
not needed for the completed baseline. The verified OS and library state is
sufficient to confirm the required AmigaOS 3.2 target.

## Test run and automated evidence

Native evidence is in:

```text
test-output\amiga-68000\OS32-20261124-1315\
```

The run started at `Tuesday 24-Nov-26 13:05:47` and reached:

```text
RUN FINISHED MODE=EXTENDED ID=OS32-20261124-1315
```

The host analyzer reported:

- **44 PASS**
- **0 FAIL**
- **0 SKIPPED**
- **0 BLOCKED**
- all required output checks passed.

The analyzer output is `analysis.json` in the native run directory.

## Command coverage

| Command family | Native coverage | Result |
|---|---|---|
| CLI startup / argument handling | no arguments, invalid command, invalid mode, missing values, missing TYPE, invalid paths, conflicting positions, filenames with spaces | PASS |
| V47 / UNSAFE policy | normal operation and `UNSAFE` on supported V47 | PASS |
| LIST | tree, FLAT, VERBOSE, 124 and 125 types | PASS |
| Malformed databases | empty, truncated, malformed HUNK, invalid hierarchy | PASS |
| JSON export | full 124/125 type and selected type; redirected output; repeated three times | PASS |
| JSON export errors | unknown TYPE, missing database | PASS |
| JSON import | valid, malformed, truncated, missing field, invalid schema value | PASS |
| IMPORT positioning | existing fixture plus conflict rejection; FIRST/LAST/BEFORE/AFTER remain covered by the host merge suite | Native valid import PASS; all host positioning tests PASS |
| REPLACE | existing and missing target; no output on failure | PASS |
| DELETE | leaf success, parent refusal, missing refusal, no output on failure | PASS |
| CHECK | full, verbose, selected type, 124/125 types, invalid cases | PASS / documented warnings |
| LIST ICONS / INHERITED | installed icon collection with explicit offline database | PASS |
| INFO | inherited `mp3` and direct-icon `lharc` | PASS |
| CLONEICON | host tests and disposable native mutation/format harness completed | PASS |
| SETICON / SETTOOL | host tests and disposable native mutation/format harness completed | PASS |
| ENV / ENVARC mutation | not attempted; installed assignments protected | SKIPPED for safety |

There is no standalone HELP or VERSION command in the implemented syntax.
Normal invalid-command handling prints the complete usage and returns 10.
Version 0.7.0 was obtained from successful command reports.

## Native return-code and diagnostic results

Argument, path, parser, JSON, positioning and missing-destination errors
returned 10. Successful LIST, EXPORT and offline-writer operations returned 0.
CHECK returned 5 for the expected two warnings/two unverified Default Tool
conditions and returned 0 for the selected `mp3` check.

On the supported V47 guest, the `UNSAFE` test returned 0 and its 124-line
output contained no compatibility warning. Native JSON files parsed cleanly,
and no `UNSAFE`, warning, or `DefIconsCLI:` diagnostic text appeared in any
successful JSON artifact.

At that tested revision, production source contained no `ErrorOutput()` or
`SelectErrorOutput()` references. The 26 November release follow-up later added
a guarded DOS V47 `ErrorOutput()` call for separate native diagnostic routing.
The run found no Guru, reset, hang, or incomplete command marker.

## Host-versus-native comparisons

| Artifact | Expected / host SHA-256 | Native result |
|---|---|---|
| 124-type JSON | `78090458FA1C866A94D0183E2938681CDBDD098CD061042C65E853AC73D7BB30` | Exact match |
| Imported 125-type database | `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359` | Exact match |
| Corrected 125-type database | `6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6` | Exact match |
| Delete FLAC round trip | `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba` | Exact match |

All three repeated native JSON exports were byte-identical. All five repeated
124-name LIST FLAT outputs were byte-identical and each contained exactly 124
lines. The spaced-filename copy also produced the expected LIST FLAT output.

## Icon and environment findings

Native `LIST ICONS`, `LIST INHERITED` and two `INFO` invocations returned 0.
The 124-type CHECK inspected 27 unique icons, found no missing or invalid
icons, and evaluated 8 unique Default Tools. It reported:

- 6 tools found;
- 2 tools unverified;
- 2 warnings;
- 0 errors.

These results verify read-only icon.library V47 operation and resolution.
The subsequent disposable-root harness also proved replacement, image
preservation, ToolTypes preservation, backup/rollback, CLONEICON byte identity,
and SETTOOL semantics. It reported 19 passing checks and rc=0.

Representative native format runs then passed for:

- classic planar `OS1.3/Prefs.info`;
- NewIcons `Newicons/Apps.info`;
- GlowIcon/ColorIcon `ColorIcons/AmigaMail.info`.

All three runs reported `LOADABILITY=PASS`,
`SETTOOL=PASS SETICON=PASS CLONEICON=PASS`, semantic metadata equality, valid
extended image handling, and byte-for-byte unchanged source icons.

## Stability and resource observations

Each repeated invocation was a fresh process. The historical LIST FLAT crash
case passed five times. JSON export passed three times. Valid JSON import and
the prior malformed/empty database cases completed without reset, hang, or
incomplete output.

Available fast memory changed from 261,304,176 bytes near the run's group-A
start to 261,301,616 bytes at normal completion, a 2,560-byte system-wide
difference. No task or library-open-count attribution was captured after the
transport loss, so this is not interpreted as a leak.

## Host regression results

`make test` completed successfully, including:

- parser and historical format compatibility;
- recognition-rule/editor length policy;
- database search and Workbench V47 policy;
- CHECK, resolver, clone and mutation tests;
- byte serializer round trips;
- JSON export/import and merge/delete semantics;
- positioning and argument validation;
- source/output alias and rollback protections.

The clean 68000 production build and host suite were completed from the
current worktree without a production source change.

## Failed, skipped and blocked tests

### FAIL

None in the completed host and 44-case native production run.

### SKIPPED

- Tests that would write the user's live ENV:, ENVARC:, installed icons, or
  preferences. The task's safety constraints require isolated roots.

### BLOCKED

None. Safe output-file creation-failure paths remain covered by the complete
host suite; native output absence and refusal were verified for all applicable
invalid-input cases.

## Confirmed regressions

No production regression was confirmed.

The completed native evidence supports the current production binary for all
44 exercised CLI scenarios. The missing mutation evidence prevents the full
baseline from being declared verified.

## Repeat instructions

1. Build and prepare fixtures:

   ```text
   make
   make prepare-68000-test-fixtures
   ```

2. Confirm Amigent identifies WinUAE at `127.0.0.1` as AmigaOS 3.2,
   Workbench V47 or later, and do not continue if it identifies another
   machine.

3. In an AmigaShell whose current directory is the mapped project:

   ```text
   Stack 32768
   Execute tests/DefIconsCLI_68000_Test.script <new-run-id> MODE=EXTENDED
   ```

4. After the mapped files settle, analyze deterministically on the host:

   ```text
   make analyze-amiga-regression RUN=test-output\amiga-68000\<new-run-id>
   ```

5. Build and run the separate disposable-root icon harness:

   ```text
   make test-amiga-clone
   build/test_icon_clone_amiga
   ```

6. Review `progress.log`, `analysis.json`, all STARTED/COMPLETED pairs,
   environment captures, and any blocker/failure before declaring a baseline.

## Baseline decision

**BASELINE VERIFIED**: all 44 production-CLI cases passed, the clean checksum
matched, the complete host suite passed, the disposable native icon mutation
harness passed 19 checks, and classic planar, NewIcons, and GlowIcon/ColorIcon
mutation cases all passed. The guest remained running at the final
`amiga_status` check.

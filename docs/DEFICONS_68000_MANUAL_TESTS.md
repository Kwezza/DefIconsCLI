# DefIconsCLI 0.7.0 manual 68000 crash tests

**Historical context:** The title refers to the original 0.7.0 milestone;
the script and fixture workflow have since evolved. Consult
[project status](PROJECT_STATUS.md) for current compatibility policy and
build-specific validation before using these instructions.

This suite investigates application failures separately from Amigent by
running the production `build/DefIconsCLI` executable directly in AmigaShell.
It is intended for a genuine or emulated Motorola 68000 with AmigaOS 3.2 and
is also written to retain compatibility with AmigaOS 3.1 Shell syntax.

The script is `tests/DefIconsCLI_68000_Test.script`. It performs no Amigent
calls, does not use AREXX, and does not require Python or debugging software in
the Amiga guest. Never run it from Amigent automation when investigating a
guest reset: execute it manually so the only active test process is known.

## Prepare and run

From the Windows development machine, prepare the deterministic fixtures and
ensure the normal 68000 build is current:

```text
make
make prepare-68000-test-fixtures
```

`CPU` defaults to `68000` in the Makefile. The production artifact used by the
suite is always `build/DefIconsCLI`; it does not select an older copied binary.

Map the complete project directory into the guest and set that project
directory as the AmigaShell current directory. Give the Shell a known stack
large enough for the Execute script before launching it:

```text
Stack 32768
Execute tests/DefIconsCLI_68000_Test.script 68000-20261124A
```

Omitting MODE selects SAFE. Explicit SAFE is equivalent:

```text
Execute tests/DefIconsCLI_68000_Test.script 68000-20261124A MODE=SAFE
```

Use a new run identifier for every launch. A run identifier must not contain
spaces or AmigaDOS device/path separators.

SAFE is the default recommended run and includes valid parser, INI, CHECK and
read-only icon operations plus ordinary argument errors. EXTENDED includes all
SAFE tests and adds the previously crashing empty-database and offline-writing
cases:

```text
Stack 32768
Execute tests/DefIconsCLI_68000_Test.script 68000-20261124-extended MODE=EXTENDED
```

To isolate one crash without rerunning earlier cases, select SINGLE and a new
run identifier:

```text
Stack 32768
Execute tests/DefIconsCLI_68000_Test.script 68000-repro-011 MODE=SINGLE TEST=11
```

The single-test number is decimal and may be 1 through 44. SINGLE bypasses
mode gating, so tests 11-14 and 26-32 can be reproduced individually.

## Persistent evidence

Each run is placed below the mapped project directory at:

```text
test-output/amiga-68000/<RUNID>/
```

The runner refuses an existing run directory. It never deletes prior logs and
does not fall back to `RAM:`. Before the first application invocation it:

1. creates the host-backed run directory;
2. creates `progress.log`;
3. writes and verifies a separate write-probe file; and
4. stops if the persistent log cannot be established.

Every test has a separate `<NNN>-output.txt` or `<NNN>-output.ini` file. The
project's established AmigaDOS `*><` convention redirects command stdout and
diagnostics into that one per-test file. Progress checkpoints are separate
append-only writes:

```text
STARTED TEST=026 DESC=... COMMAND=build/DefIconsCLI ...
RETURN TEST=026 RC=0 EXPECTED=0
RESULT TEST=026 MATCH
VERIFY TEST=026 PARSER=OK HOST_BYTE_CHECK=REQUIRED
COMPLETED TEST=026
```

The STARTED checkpoint is written and checked before DefIconsCLI starts. The
command return code is captured immediately into a Shell variable; no unrelated
command is allowed between the invocation and that capture. A command reset
therefore leaves a STARTED line with no matching COMPLETED line. If a run ends
normally, `RUN FINISHED` is the final progress entry.

Output redirection opens and closes each checkpoint as an individual AmigaDOS
command, which avoids relying on one long-lived buffered progress file. The
production INI exporter explicitly flushes output, and its list and CHECK
paths flush their completed stdout streams. Nevertheless, AmigaDOS and the
mapped host filesystem provide no cross-filesystem durability guarantee. A
hard emulator stop or host-side filesystem failure can still lose the last
write even though the Shell returned. Preserve the mapped directory after a
crash and inspect the files on the development PC before restarting.

Native `C:Avail` output is captured at run start, after groups A-F, and at a
normal run end. These files are resource observations, not leak proof.
Created output files, Shell/host caching, and emulator resets can all change
reported free memory.

## Safe restart and reproduction

Do not rerun against the original run identifier. After a reset:

1. wait for the guest and mapped filesystem to settle;
2. inspect the host copy of `progress.log`;
3. find the final STARTED entry with no COMPLETED entry;
4. inspect that test's command and partial output file; and
5. use SINGLE with a fresh run identifier to reproduce that exact test.

The script never reboots, retries, or restarts the emulator. It does not modify
installed `ENV:`, `ENVARC:`, DefIcons preferences, DefIcons icon collections,
startup files, assignments, or any installed system path. Its writer cases
create only explicitly named files in the new
`test-output/amiga-68000/<RUNID>/` directory. Rejected writer cases also verify
that their requested output file is absent.

Successful IMPORT, REPLACE and DELETE outputs are reparsed with the production
executable into a separate verification file. The writer also reparses and
validates its staged output internally before publication. The suite does not
depend on the optional external `Compare` command. Calculate SHA-256 on the
development PC after a native run to prove byte identity; the prepared
references are:

```text
124 types:       3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA
125 types:       18C37E02D0A0523259C5BED2EDB8A329FE02E687843F6EA3BB2B9CA1A94B3359
corrected 125:   6563255FB822EF51AB62B8D4BCA437D5750E2C015A4ABB138F2A5577A99001F6
```

## Return-code interpretation

`FAILAT 21` lets deliberate application outcomes 0, 5, 10 and 20 continue to
the next case. DefIconsCLI mappings used by the suite are:

- `0` (`RETURN_OK`): operation completed with no warnings;
- `5` (`RETURN_WARN`): documented warning or unverified CHECK condition;
- `10` (`RETURN_ERROR`): controlled argument, database, resolution, or
  validation error;
- `20` (`RETURN_FAIL`): insufficient memory or equivalent failure.

No test assumes 20 is a pass. CHECK and icon-resolution outcomes can depend on
the installed icon collection and Default Tool paths. A controlled 10 is
recorded as `UNVERIFIED_ENVIRONMENT` for those environment-sensitive read-only
cases rather than being called a parser pass or application defect. CHECK
return 5 is recorded as `MATCH_WARNING`, not an unexpected failure.

## Numbered test inventory

| Test | Mode | Command group and purpose | Expected return |
|---:|---|---|---|
| 001 | SAFE | no arguments | 10 |
| 002 | SAFE | invalid command | 10 |
| 003 | SAFE | invalid LIST mode/option | 10 |
| 004 | SAFE | INFO missing TYPE | 10 |
| 005 | SAFE | LIST missing DATABASE value | 10 |
| 006 | SAFE | LIST with nonexistent database | 10 |
| 007 | SAFE | LIST valid 124-type database | 0 |
| 008 | SAFE | LIST FLAT valid 124-type database | 0 |
| 009 | SAFE | LIST VERBOSE valid 124-type database | 0 |
| 010 | SAFE | LIST valid 125-type FLAC database | 0 |
| 011 | EXTENDED | LIST empty database; prior native reset | 10 |
| 012 | EXTENDED | LIST truncated database | 10 |
| 013 | EXTENDED | LIST malformed hunk | 10 |
| 014 | EXTENDED | LIST invalid hierarchy | 10 |
| 015 | SAFE | full INI export, 124 types | 0 |
| 016 | SAFE | selected `mp3` INI export | 0 |
| 017 | SAFE | full INI export, 125 types | 0 |
| 018 | SAFE | INI export invalid TYPE | 10 |
| 019 | SAFE | INI export missing database | 10 |
| 020 | SAFE | CHECK, 124 types | 0, 5, or environmental 10 |
| 021 | SAFE | CHECK VERBOSE, 124 types | 0, 5, or environmental 10 |
| 022 | SAFE | CHECK TYPE=mp3 | 0, 5, or environmental 10 |
| 023 | SAFE | CHECK, 125 types | 0, 5, or environmental 10 |
| 024 | SAFE | CHECK unknown TYPE | 10 |
| 025 | SAFE | CHECK invalid database path | 10 |
| 026 | EXTENDED | valid FLAC IMPORT; prior illegal-instruction report | 0 |
| 027 | EXTENDED | IMPORT malformed INI | 10 |
| 028 | EXTENDED | REPLACE existing FLAC definition | 0 |
| 029 | EXTENDED | REPLACE missing FLAC definition | 10 |
| 030 | EXTENDED | DELETE existing FLAC leaf | 0 |
| 031 | EXTENDED | DELETE parent `sound` | 10 |
| 032 | EXTENDED | DELETE missing type | 10 |
| 033 | SAFE | LIST ICONS on 124-type fixture | 0 or environmental 10 |
| 034 | SAFE | LIST INHERITED on 124-type fixture | 0 or environmental 10 |
| 035 | SAFE | INFO inherited type `mp3` | 0 or environmental 10 |
| 036 | SAFE | INFO direct-icon type `lharc` | 0 or environmental 10 |
| 037 | SAFE | LIST FLAT with a database filename containing spaces | 0 |
| 038 | SAFE | UNSAFE is accepted without a V47 warning | 0 |
| 039 | SAFE | conflicting IMPORT positioning options | 10 |
| 040 | SAFE | LIST FLAT repeated five times | 0 |
| 041 | SAFE | INI export repeated three times | 0 |
| 042 | EXTENDED | truncated INI import | 10 |
| 043 | EXTENDED | INI with a missing required field | 10 |
| 044 | EXTENDED | INI with an invalid version field | 10 |

EXTENDED also runs every SAFE test. SINGLE runs exactly the selected numbered
case after the same fixture, logging and resource prechecks.

## Fixture provenance and changes

The fixture preparer copies the current `tests/DefIconsSetting` as the known
124-type source. It creates the 125-type FLAC database and corrected
replacement with the same host merge utility linked into production. It derives
empty, truncated, malformed-hunk and invalid-hierarchy variants at the exact
corruption offsets already exercised by the host format-compatibility tests.
Preparation overwrites only `tests/fixtures/68000/`; it does not touch production
preferences.

The selected DefIcons database contains icon Default Tool metadata such as
`System:Prefs/Pointer`. CHECK may therefore probe a `SYSTEM:` path in tests
020, 021 and 023. If that assignment is absent, DOS can request the SYSTEM:
volume. The script does not create or remove assignments. For a read-only
investigation, cancel the requester and accept the unverified result, or
explicitly point it at the intended system volume; retain which choice was made
with the run evidence.

After copying the persistent run directory back to the development machine,
validate the progress log, INI, repeated outputs, and known database hashes:

```text
make analyze-amiga-regression RUN=test-output\amiga-68000\<RUNID>
```

The analyzer writes `analysis.json` into the run directory and exits nonzero
unless the selected run is a completed, fully verified baseline. The result
classifications are PASS, FAIL, SKIPPED and BLOCKED. A completed production
CLI run does not by itself cover the separate disposable-root native icon
mutation harness:

```text
make test-amiga-clone
```

Run the resulting `build/test_icon_clone_amiga` only on the disposable
`RAM:DefIconsCLI-v040-20261118` root established by that test program. This
is the safe native path for CLONEICON/SETICON/SETTOOL metadata and rollback
verification; the production CLI must not be pointed at the user's installed
ENV: or ENVARC: icon collections for regression testing.

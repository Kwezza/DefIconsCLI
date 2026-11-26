# DefIconsCLI project status

Status date: 25 November 2026
Version: 0.8.0

Historical emulator and earlier real-hardware results below are labeled by
target. The JSON export validation on 19 November used `192.168.0.86`; earlier
icon-management tests used `192.168.11.195`.

Milestone: INI recognition-definition exchange, Workbench V47 compatibility policy, read-only configuration
CHECK diagnostics, safe default icon assignment, Default Tool management,
read-only JSON export, positioned offline JSON merge, offline leaf-entry
deletion, and direct recognition-definition replacement

## Current INI milestone

The `main` production exchange format is now DefIcons INI version 1. The
preserved `JSON` branch remains unchanged as the historical JSON
implementation. Production `EXPORT INI` streams either one portable
recognition definition or an ordered full-database document; `IMPORT INI`
still handles one definition and reuses the established merge and replacement
engines. JSON is no longer present in the production 68000 link.

Host validation reconstructs all 124 archived recognition records
byte-for-byte, covers every production opcode and signed/numeric boundary, and
runs the existing exhaustive merge, replacement, positioning and deletion
regressions with INI input. The 68000 production build completed without
compiler warnings. Native Amiga validation for the new executable is tracked
separately in `INI_IMPLEMENTATION_REPORT.md`; historical JSON native evidence
below is retained as historical evidence and is not claimed as an INI retest.

## Overview

DefIconsCLI is a standalone AmigaShell application in its own repository,
independent of iTidy2. It reads a DefIcons database snapshot, preferring
`ENV:deficons.prefs`, then `ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`, and reports its ordered type
hierarchy. Version 0.5.1 keeps `ENVARC:Sys` as the primary persistent icon

## BACKUP and RESTORE host validation

The 25 November 2026 host milestone now exercises the production BACKUP and
RESTORE transaction code rather than only its argument parser. A host DOS
backend in `tests/host_dos` supplies isolated `ENV:`, `ENVARC:` and `SYS:`
roots and deterministic filesystem faults. The new
`test-backup-restore` Makefile target ran 39 filesystem and fault-injection
scenarios; all 39 passed, and the complete existing host regression suite also
passed.

Normal, partial-write, rename, verification, alias, independent ENV/ENVARC,
cleanup and rollback paths are covered. The tests use different recovery
contents for active and persistent destinations and verify that ENVARC is
committed before ENV. They also verify retained recovery files and diagnostics
when rollback itself fails. No native Amiga command or assignment was used for
this milestone.

The tests exposed and fixed three transaction defects: destination paths were
erased during restore preparation, failed staged verification left a temporary
file behind, and a failed rollback deletion incorrectly cleared committed
state. Restore alias protection was also extended to implicit destinations
and to aliased ENV/ENVARC destinations whose database file does not yet exist.

The production 68000 executable rebuilt with VBCC without compiler warnings.
It is 123,592 bytes with SHA-256
`AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`.
The detailed result matrix is in
`docs/BACKUP_RESTORE_VALIDATION_REPORT.md`. Version 0.5.1 keeps `ENVARC:Sys` as the primary persistent icon
inventory, retains `CLONEICON`, and adds `SETICON` and `SETTOOL` for
recognized types, plus offline `DELETE TYPE=<name>` for leaf definitions.
`LIST ICONS` and `LIST INHERITED` do not probe `ENV:`; a specific active
inspection is available through `INFO TYPE=<name>`.

### Native BACKUP and RESTORE status (25 November 2026)

The staged 68000 executable was verified byte-identical on the configured
WinUAE AmigaOS 3.2 guest. Native single-operation BACKUP and RESTORE cases,
binary comparisons, immutable-backup reuse, the offline edit/restore workflow,
default installed-database BACKUP, and separate 10-cycle and 50-cycle stress
runs passed.

The following 300-cycle stress run did **not** pass. It completed 26 cycles,
then the production `build/DefIconsCLI` process displayed an illegal-
instruction Software Failure (`80000004`) during the next BACKUP verification.
The user suspended the requester rather than rebooting, preserving the task at
hunk offsets `+$4342` and `+$4190` inside
`src/deficons_backup_amiga.c`. The suspended child kept Amigent's stress job
and cycle log open. A single-command retest could not start, and no reboot was
performed.

The native single-pass rollback harness completed 8/8 scenarios. Its
distinct-original dual-destination refinement was not rerun after the stress
crash. True physical-alias handling, RAM write-protection semantics, editor
compatibility, and post-crash resource comparisons remain incomplete. The
current ENV/ENVARC database copies were read-only and byte-identical; current
activation/reload behavior remains unproven.

The exact executable has now been relinked with map output to a byte-identical
123,592-byte image. The reported hunk offsets are normal instructions
immediately after DOS calls: `+$4342` follows `Read` in
`output_bytes_equal`, and `+$4190` follows `Write` in `write_all`. They are
preserved caller evidence, not verified fault PCs. A later Amigent connection
failure prevented further inspection of the suspended task. The investigation
report is `docs/BACKUP_RESTORE_CRASH_INVESTIGATION.md`.

Native milestone classification: **READY WITH KNOWN LIMITATIONS**. The
clean-boot 300-cycle reproduction described below passed with JIT disabled.
The exact original fault PC, completed distinct-original rollback test,
editor checks and stable post-run resource comparison remain outstanding.
No production correction has been established. Live installed-database
restoration and recognition-rule activation remain awaiting verification.

| Area | Classification |
|---|---|
| BACKUP functionality | Verified |
| RESTORE functionality on disposable databases | Verified |
| Transaction integrity | Verified for tested scenarios |
| Rollback mechanisms | Verified for tested scenarios |
| Native stability with JIT disabled | Verified for tested workload |
| Native stability with JIT enabled | Unresolved intermittent exception |
| Resource leak assessment | Inconclusive |
| Live installed database restoration | Awaiting verification |
| DefIcons recognition-rule activation | Awaiting verification |

A typical user is unlikely to execute the tested 600 BACKUP and RESTORE
commands in 42 seconds. A more representative workflow is one backup,
several recognition-definition imports, a few default-icon and Default Tool
changes, validation and an occasional restore. The stress workload is
substantially more intensive than normal use. That context does not excuse a
possible programming defect, but it is relevant to investigation priority
because repeated native diagnostics and host tests have not reproduced it.

The 25 November native component-isolation milestone then established clean
results for runtime startup/shutdown, bounded DOS Read/Write, production
verification/copy, `memcmp`, allocation guards, file operations, repeated
parser cleanup and the eight-scenario transaction rollback harness. RAM-backed
and disk-backed I/O passed 100 repetitions, the production verifier passed
1,000 internal repetitions, and 1,000 external TestEmpty processes passed.
The original suspended `build/DefIconsCLI` task remained untouched with the
same stack and return-address evidence. Details and the result matrix are in
`docs/NATIVE_COMPONENT_DIAGNOSTICS_REPORT.md`. These isolated passes narrow the
next experiment but do not fix or explain the original `80000004` exception.

The subsequent clean-boot experiment used the same byte-identical production
executable after the user disabled WinUAE JIT. It completed all 300 requested
alternating BACKUP/RESTORE cycles: 300 successful BACKUP operations, 300
successful RESTORE operations, no unexpected production return code, and
byte-identical original, backup and restored databases. No Software Failure or
retained `DefIconsCLI` task was observed. The live JIT state was user-confirmed
rather than independently exposed by Amigent. The run is classified
**PASS WITH JIT DISABLED**; it does not prove that JIT caused the original
failure or that the defect is fixed. Full results and the additional clean-
reboot/monitoring variables are in
`docs/BACKUP_RESTORE_JIT_COMPARISON_REPORT.md`.

## Known issues

During extended automated testing under WinUAE with JIT enabled and
fastest-possible CPU emulation, one intermittent illegal-instruction exception
(`80000004`) was observed.

Extensive host regression testing and isolated native component testing did
not reproduce the failure. The identical production executable subsequently
completed 300 consecutive BACKUP and RESTORE cycles with JIT disabled, with no
crashes or binary verification failures.

The underlying cause has not been established. Users experiencing unexpected
instability under WinUAE are advised to try disabling JIT compilation. The
issue remains documented for future investigation if further evidence becomes
available. DefIconsCLI does not block JIT, add artificial delays or change
compiler settings without evidence that such measures are necessary.

## Workbench compatibility policy

DefIconsCLI 0.7.0 officially requires `workbench.library` V47 or newer. The
startup guard opens the installed `workbench.library` with minimum version
zero, reads the library-node version and revision, and closes it. A failed
open is handled as an unsupported or missing Workbench installation. The guard
also records Exec and DOS major/revision values for diagnostics, but does not
substitute either one for the actual Workbench library version. Kickstart and
Workbench versions are explicitly not assumed to match.

The probe uses only Exec `OpenLibrary`/`CloseLibrary` and public library-node
fields that are available on the older installations of interest. No
Workbench function-table call is made. The executable does not automatically
open Workbench or require `icon.library` at process startup; `icon.library`
remains deferred until a command needs icon resolution. VBCC's normal C
startup opens DOS before `main` because command-line processing is DOS based.
No AmigaOS 3.2-specific call is made during that startup sequence.

At V47 and above, execution continues unchanged. A simulated V48 passes the
greater-than-or-equal policy floor, but future versions are allowed and not
claimed as independently verified. At V40, V44, V45 or V46, or when the
library cannot be opened, ordinary commands report the detected values on
stderr and return 10 before database, icon, JSON or mutation operations.

`UNSAFE` is accepted globally by every command family, applies only to the
current process, and is not persisted. On a below-minimum installation it
warns on stderr that execution may crash or reset the Amiga. It bypasses only
the Workbench floor. It does not bypass the `icon.library` v44 mutation floor
or any existing argument, validation, output-protection, alias, REPLACE,
DRYRUN, APPLY/SAVE, verification or rollback check.

The 24 November 2026 implementation passed the complete host regression suite
and rebuilt as a 68000 VBCC executable without compiler warnings. The native
V47 pass path was then retested on the intended WinUAE 68030 AmigaOS 3.2
guest. Its installed and loaded components reported `workbench.library`
47.42, Exec 47.10, DOS 47.30 and `icon.library` 47.5; the status summary
identified the overall Workbench as 47.5. Ordinary and `UNSAFE` `LIST FLAT`
invocations both returned 0 and produced identical stdout with no diagnostic.
The full 36-test extended persistent-log script also completed with all
expected outcomes, including byte-identical IMPORT, REPLACE and DELETE output
databases; its log is
`test-output/amiga-68000/wb-v47-guard-20261124b/progress.log`.

The guard was then retested after switching the same WinUAE endpoint to the
intended floppy-boot AmigaOS 3.1 68000 guest. `workbench.library` was 40.5,
Exec was 40.10 and loaded DOS was 40.3. A normal `LIST` with a deliberately
nonexistent database returned 10 and printed only the V47 requirement,
detected versions and "no database or application operation was attempted";
there was no database-open diagnostic. The emulator remained running after
the guard-only check.

After explicit user authorisation that crashes were acceptable, two separate
disposable OS 3.1 `UNSAFE` experiments were performed:

- `LIST FLAT` of the 124-type fixture wrote its STARTED marker, then the
  emulator reset before producing any return-code marker or redirected stdout.
  The Workbench requester identified an illegal-instruction
  `Software Failure`, `Error: 8000 0004`, task `00201620`.
- After rebooting the same OS 3.1 guest, a valid FLAC `IMPORT JSON` with
  `UNSAFE` likewise wrote only its STARTED marker. Amigent disconnected before
  a return code or completion marker. The Workbench requester confirmed a
  second illegal-instruction `Software Failure`, `Error: 8000 0004`, task
  `002F1244`; no output preferences database was present.

These checks were not retried. Their persistent logs are in
`test-output/amiga-68000/unsafe-os31-read-20261124/progress.log` and
`test-output/amiga-68000/unsafe-os31-import-20261124/progress.log`.
They show why `UNSAFE` is an explicit crash-risk experiment rather than an
OS 3.1 compatibility mode. The reset on an ordinary 124-type list also means
the result cannot safely be generalized as limited to the earlier
empty-database or import-specific failures.

An earlier examined AmigaOS 3.2-style startup configuration linked `RAM:ENV`
externally to `ENVARC:` and assigned `ENV:` to `RAM:ENV`; that historical
observation is not assumed to describe the current hardware target. The
real-hardware assignments and observed active paths are recorded below.
Older eager-copy configurations remain supported. DefIconsCLI neither
changes assignments nor bulk-copies the archive.

## Current Amigent / WinUAE environment

On 23 November 2026, the successful validation `amiga_status` call identified
the configured WinUAE profile at `127.0.0.1`, running AmigaOS 3.2, Kickstart
47.111, Workbench 47.5 and a 68040 with FPU. It returned 2,080,768 bytes of
chip RAM and 268,435,456 bytes of fast RAM, with 2,056,680 and 261,506,392
bytes free, respectively. `Version` on the active guest daemon identified
`Workbench:Programs/Amigent/amigentd` as Amigent 1.5.0. The current tools did
not expose the numeric daemon protocol, so no protocol version is inferred
from the earlier 1.4.0 / protocol 6 setup. The physical A600 remains separately
registered and was not contacted. A later completion-time reconnect to the
saved `WinUAE` entry was refused by port 6801, so no native command was
repeated; the completed, downloaded validation run is preserved separately.

Read `docs/AMIGENT_1_4_TESTING_PLAN.md` before Amiga integration work. It
records which Amigent 1.4 actions returned results, which failed or were not
verified, and how the tools can improve resource-leak, error-path, crash, and
Workbench testing. MCP tool availability is session-dependent; check the
target identity first and never treat release-note descriptions as test
evidence. Do not modify installed ENV:/ENVARC: icons, DefIcons recognition
rules, startup files, or memory through Amigent.

Only explicit `CLONEICON`, `SETICON`, or `SETTOOL` `APPLY`/`SAVE` writes an
icon; all three default to read-only DRYRUN. `EXPORT JSON` is read-only.
`IMPORT JSON`, `REPLACE`, and `DELETE` write only a newly created, explicitly named
preferences file; neither installs or activates it. No command changes
installed DefIcons preferences, Workbench settings, or the running DefIcons
process. DELETE removes no default icon or associated metadata and does not
open `icon.library`. The parser's existing hunk and action validation has not
been weakened.

Database-writing paths now include an AmigaOS 3.2 DefaultIcons editor
compatibility guard. Before creating output, DefIconsCLI scans both the source
database and an imported rule and rejects variable recognition operands whose
escaped display representation reaches 80 characters. This protects the
Offline JSON merge workflow from generating preferences known to expose
long-rule failures in the official 3.2 Advanced Settings UI. It is not a
format-version detector or a DefIcons binary-format limit. Read-only parsing,
listing, information lookup, and JSON export retain their existing behavior.
REPLACE and DELETE can repair a targeted incompatible rule because they
validate compatibility on the resulting database; an unrelated incompatible
operand left in that result remains fatal.

## AmigaOS 3.1 floppy-boot compatibility testing

On 24 November 2026, the saved `WinUAE` target at `127.0.0.1` was positively
identified as the intended floppy-boot AmigaOS 3.1 guest before native
commands were run. It reported:

- AmigaOS 3.1, Kickstart 40.63 and Workbench 38.36;
- 68000 with no FPU;
- 2,096,128 bytes total Chip RAM and 8,388,608 bytes total Fast RAM;
- `icon.library` 40.1, `dos.library` 40.3 and
  `workbench.library` 40.5;
- `ENV:` assigned to `Ram Disk:ENV`, `ENVARC:` assigned to
  `Workbench2.1:Prefs/Env-Archive`, and valid `SYS:`, `RAM:`, `C:`, `L:` and
  `LIBS:` assignments;
- no installed `deficons.prefs` database and no persistent DefIcons icon
  collection in `ENVARC:Sys` or `SYS:Prefs/Env-Archive/Sys`.

The requested “8 MB Chip RAM” configuration was not observed. The guest
reported the standard 2 MB Chip allocation plus 8 MB Fast RAM.

All transferred inputs and generated outputs were confined to the disposable
RAM drawer `RAM:DefIconsCLI-Test-OS31-20261124-0945`. The production 68000
executable was 116,988 bytes with SHA-256
`2F18DB2596C14DE57EC971E4A7BFFA7F3104ACE56615FA54B4E3DD597F514F3B`.
The 2,752-byte fixture retained SHA-256
`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`;
round-trip transfer verification matched both files and the JSON fixtures.
No installed preference, icon, assignment, startup file or floppy-disk content
was modified.

Verified read-only results:

- `LIST`, `LIST FLAT` and `LIST VERBOSE` returned 0, reconstructed all 124
  types and retained the expected hierarchy. `LIST FLAT` remained name-only.
- Full JSON export returned 0 and the 107,733-byte result was byte-identical to
  the host reference, SHA-256
  `78090458FA1C866A94D0183E2938681CDBDD098CD061042C65E853AC73D7BB30`.
- `EXPORT JSON TYPE=mp3` returned 0 and the 632-byte result matched the host
  reference, SHA-256
  `B8CF9FDFA534981D73A4B6389B6115E94621913B658BB260E4505A62DA18F570`.
- A separately prepared 125-type FLAC fixture listed all 125 names in the
  expected hierarchy and exported a 108,732-byte JSON document byte-identical
  to the host result, SHA-256
  `31242449FA84B503BE161248E6385D7FB2D9FBEFB68B61CBA1A664EDE62AA960`.

`CHECK` safely opened the OS 3.1 `icon.library` and validated both database
structures, but no DefIcons icon root existed. The 124-type full and verbose
checks returned 10 with 124 invalid/missing effective-icon results; the
125-type FLAC check returned 10 with 125. `TYPE=mp3` returned the controlled
`effective icon could not be loaded` error (DOS 205). These are not parser
failures: they correctly reflect the floppy-based guest's absent DefIcons
installation. Consequently, CHECK cannot be classified as a complete
environmental pass.

The remaining test phases exposed a native blocker:

1. Running `LIST` on the disposable empty database caused a guest reset
   before a controlled return code was available.
2. A valid `IMPORT JSON` from the 124-type database into the same RAM drawer
   also crashed the guest. The Workbench requester showed:
   `Software Failure`, `Error: 8000 0004`, `Task: 002E52B8`.
3. One authorized controlled retry from an AmigaDOS script with `Stack 32768`
   still lost the guest, disproving an inherited 4 KiB Shell stack as the
   complete cause.
4. REPLACE, DELETE, remaining malformed databases and all post-crash tests
   were stopped rather than repeatedly crashing the emulator.

The captured fault is an illegal-instruction guru. Amigent did not retain a
guru address, debug line or `DefIconsCLI` task after reset, so the native
failure cannot yet be localized to a particular opcode or function. Host
parser/import tests remain clean, and the 68000 production build is explicit,
but that does not supersede the reproduced native failure. No production code
was changed to mask it.

Memory snapshots were recorded from the AmigaOS 3.1 guest:

- initial steady-state snapshot: 1,987,528 Chip RAM free and 7,552,232 Fast
  RAM free;
- later snapshot after reset and RAM fixture staging: 1,501,664 Chip RAM free
  and 7,460,360 Fast RAM free;
- a subsequent stable status reported the same Chip allocation and 7,460,336
  Fast RAM free.

The intervening resets, volatile RAM workspace and Amigent daemon activity
prevent these values from proving or excluding a DefIconsCLI leak. No peak
allocation or 20/300-cycle stability claim is made.

The native compatibility matrix is therefore:

| Feature | AmigaOS 3.1 result | Notes |
|---|---|---|
| LIST / database parsing | PASS | 124- and 125-type fixtures |
| EXPORT JSON | PASS | Full and selected-type exports matched host bytes |
| CHECK | PARTIAL | Database/hierarchy passed; icon checks failed because no icon collection exists |
| IMPORT JSON | FAIL / blocked | Valid command reproduced illegal-instruction guru and guest reset |
| REPLACE | UNTESTED | Stopped after repeated native crashes |
| DELETE | UNTESTED | Stopped after repeated native crashes |
| LIST ICONS / INHERITED | PARTIAL / not executed | CHECK established missing icon roots; listing commands were not claimed as run |
| INFO | UNTESTED | No usable icon collection |
| CLONEICON | UNTESTED | Safe isolated-root phase not reached |
| SETICON / SETTOOL | UNTESTED | `icon.library` 40.1 is below the v44 mutation floor; the version rejection was not re-executed after the crashes |

The new Workbench guard was rerun on that same historical guest. A normal
invocation rejected `workbench.library` V40.5 with return 10, reported Exec
40.10 and DOS 40.3, and stated that no database or application operation was
attempted. The guest remained running. The guard is a policy boundary, not a
fix for the illegal-instruction resets. In the separately authorised
override experiment described above, ordinary LIST and valid IMPORT
operations crashed/reset before a controlled return code. This confirms that
the guard protects normal invocation on OS 3.1 but `UNSAFE` exposes runtime
failures rather than making the application supported.

AmigaOS 3.1 is not advertised as supported. Read-only database
parsing and JSON generation are promising, but a reproducible malformed-input
crash and a valid offline-import crash are release-blocking. The next step is
controlled native fault localization if unsafe experimentation is explicitly
authorized. Any deeper fix must be regression-tested on the existing AmigaOS
3.2 target; the startup guard itself does not repair the old crashes.

## 0.7.0 read-only configuration CHECK

The production command now provides:

```text
DefIconsCLI CHECK
DefIconsCLI CHECK VERBOSE
DefIconsCLI CHECK TYPE=<name>
DefIconsCLI CHECK TYPE=<name> VERBOSE DATABASE=<path>
```

CHECK reuses `deficons_parse_database`, `deficons_compatibility_check_database`
and `IconResolver`. It does not implement a second parser or inheritance walk.
The production parser remains authoritative for hunk structure, record and
operand boundaries, transitions, supported opcodes, type names, duplicate exact
names, termination, padding, size and hierarchy. A successful parse also
establishes the hierarchy report. Case-insensitive duplicate names that parse
as distinct binary names are reported as ambiguous errors. Excessively long
editor operands are warnings, not corruption.

Persistent icon checks follow the established `ENVARC:Sys` and
`SYS:Prefs/Env-Archive/Sys` fallback policy. Resolver caching is retained:
valid direct, inherited and generic fallback icons are decoded once, and
shared effective Default Tool paths are probed once. Direct absence with a
usable ancestor is normal. A corrupt icon is `ERROR` and is not silently
converted to inheritance. `TYPE` checks the selected definition and its
effective chain without unrelated type findings; normal whole-database CHECK
deduplicates failures attributable to a shared ancestor.

DiskObject inspection checks a decoded icon type and bounded ToolTypes array
and string traversal. It releases every loaded DiskObject. ToolTypes are not
interpreted as paths; structurally unsafe or excessively large traversal is
reported as unverified. Assign-based and absolute-looking Default Tools are
opened read-only to establish that the path exists. Bare/relative command
names and inaccessible locations are unverified; no executable is launched
and existence does not imply executability.

Return codes for CHECK are: 0 for no findings, 5 for warnings or unverified
conditions, 10 for database/icon errors, invalid arguments or output failure,
and 20 for insufficient memory. CHECK never modifies databases, icons,
assignments, Workbench state or Default Tools. Orphan `def_*.info` detection,
repair, deletion and artwork validation remain deliberately excluded.

Host evidence on 24 November 2026 covers direct, multi-level inherited,
fallback, missing, corrupt, shared, missing/existing/empty/unresolvable
Default Tool, ToolTypes, selected type, verbose, malformed database and cache
behavior. The complete existing regression suite passes. The VBCC 68000 build
passes without warnings; the production executable is 116,912 bytes with
SHA-256
`00C5F5F5B37FEE9CFC9F4DB3FD91C7D0F267700E33A43DBFF235D5D2155CC0D1`.

On 24 November 2026, native WinUAE validation used the confirmed `WinUAE`
target at `127.0.0.1`, AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 and a
68040. The executable and 2,752-byte fixture were uploaded to the unique
disposable drawer `Work:DefIconsCLI-Check-20261124-0829`. The downloaded
executable matched the production SHA-256 before testing.

The first native CHECK correctly exposed a dispatch integration defect: CHECK
entered the JSON export branch. That was fixed before the successful retest;
the complete host suite and 68000 build were rerun. The corrected native full
and verbose explicit-database checks returned 5 and consistently reported 124
types, 27 direct icons, 97 inherited types, zero missing/invalid icons and
27 unique icon decodes. The live fixture reported eight unique Default Tool
checks: six found, two unverified, two project-icon warnings and no missing
tools.

Targeted native checks established:

- `TYPE=lharc` against the copied database: direct icon, Default Tool found,
  return 0.
- `TYPE=prefs` against the copied database: direct icon, inaccessible
  `System:Prefs/Pointer` reported as unverified, return 5.
- `TYPE=mp3 VERBOSE`: inherited from `sound`, existing `MultiView` Default
  Tool, one icon inspection, return 0.
- `TYPE=lharc` with default database selection: `ENV:deficons.prefs`, return 0.
- Unknown type and missing explicit database: return 10 with controlled
  diagnostics.

The copied 2,752-byte database was downloaded after all CHECK commands and
remained byte-identical with SHA-256
`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
State comparison showed an increase in available Fast RAM and no retained
icon-library, task or public-port delta attributable to CHECK; the unrelated
`amigent-monitor` task and port ended during the interval. Controlled corrupt
and missing-icon installation fixtures were intentionally not created because
CHECK's production roots are installed `ENVARC:Sys` paths; those cases remain
covered by host injection rather than mutating the live installation.

The read-only alternative-database extension is host-verified. Explicit
`DATABASE` is now accepted by every LIST mode and `INFO`, using the same
bounded loader and parser as CHECK and EXPORT. A failed explicit read is
attempted once without installed-database fallback. Synthetic selected
databases cover an additional type, a deleted type, and a replaced
recognition record; LIST, LIST ICONS, LIST INHERITED and INFO all use the
selected hierarchy. Omitted-DATABASE behavior remains covered by the
existing database-search and command regressions. The updated 68000
executable is 116,988 bytes with SHA-256
`2F18DB2596C14DE57EC971E4A7BFFA7F3104ACE56615FA54B4E3DD597F514F3B`.
Native command-matrix retesting completed on 24 November 2026 after the
WinUAE daemon answered again. The 116,988-byte executable and a 2,776-byte
offline database containing the added `flac` definition were copied only to
`RAM:`. All six requested explicit-database commands passed:

- `LIST DATABASE=RAM:test.prefs`: return 0, selected source shown, 125 types.
- `LIST FLAT DATABASE=RAM:test.prefs`: return 0, names-only output and 125th
  entry `flac`; no banner or total was added.
- `LIST ICONS DATABASE=RAM:test.prefs`: return 0, 125 types, with `flac`
  inherited from `sound` using the persistent archive.
- `LIST INHERITED DATABASE=RAM:test.prefs`: return 0, `flac` inherited from
  `sound`, 98 types without verified direct persistent icons.
- `INFO TYPE=flac DATABASE=RAM:test.prefs`: return 0, parent `sound`,
  generation 3, active and persistent inheritance both reported as SAME.
- `CHECK DATABASE=RAM:test.prefs`: return 5, 125 types, 27 direct, 98
  inherited, no missing/invalid icons, with the live system's two warnings
  and two unverified Default Tool conditions.

The 2,776-byte RAM database was downloaded after the six checks and retained
SHA-256
`18C37E02D0A0523259C5BED2EDB8A329FE02E687843F6EA3BB2B9CA1A94B3359`.
The RAM executable and database were then deleted; no installed preference or
icon path was written.

## 0.6.0 direct recognition replacement

The production `IMPORT JSON ... REPLACE` operation directly substitutes an
existing type's validated action stream. It supports leaves, parents with
descendants and root definitions, preserves exact stored names, hierarchy
transitions and all unrelated records, and handles shorter and longer records.
It is not an insertion, upsert, move, rename, icon operation or installed
preferences update.

Host testing establishes:

- Identical FLAC replacement and correction/restoration byte identity.
- Parent modification/restoration with descendants unchanged.
- Equal, shorter and longer records; case-insensitive names; stored-case
  retention; root definitions; and first, middle, last and only-child shapes.
- Rejection of missing/ambiguous targets, mismatched parents, malformed JSON,
  positioning conflicts and duplicate/value-bearing REPLACE switches.
- Repair of a structurally valid editor-incompatible target while requiring
  the final database to pass the compatibility guard.

The complete host suite passes. The 68000 production build is 109,020 bytes
with SHA-256
`076E849F934F33759D7F3368EA70A184E12BDA230F2C81AC9AA0C4E91ECF3107`,
up 5,836 bytes from the 0.5.1 executable. VBCC emitted no compiler warnings.

The 23 November 2026 Amigent 1.5.0 validation completed the 0.6.0 native
command, byte, hierarchy and resizing checks in the disk-backed
`Work:DefIconsCLI-Replace-20261123-1408` workspace. The clean host build and
complete regression suite passed. Baseline FLAC insertion, identical
replacement, corrected replacement, restoration, shorter parent replacement,
longer root replacement, longer leaf replacement and all restorations returned
0. Every downloaded native database was byte-identical to its host reference.
The modified databases and the FLAC-restored database also exported native
JSON byte-identical to host JSON.

The key hashes were:

- FLAC baseline, identical replacement and every restored result: 2,776 bytes,
  `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
- Corrected FLAC, equal-length replacement: 2,776 bytes,
  `6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6`.
- Shorter `sound` parent record with 11 descendants: 2,776 bytes,
  `d2ec1c1bf2754c5ae7132307360f71bc90677cd0f156152d309f541d6b7826de`.
- Longer `project` root record with 124 descendants: 2,776 bytes,
  `dc4f6335064d83bee6eaa0a86f3c1e3d11a8c9a7b9145c469b193f4fd498fb88`.
- Longer FLAC leaf record: 2,776 bytes,
  `12dd81e699c83592696edfd0bd24aca2adf9331989936197fe3cf89ac0e675fc`.

Each successful replacement reported 125 original/resulting types, 124
unrelated records preserved, and passing hierarchy, position and output
verification. Native failure cases for a missing target, mismatched parent,
malformed JSON, positioning conflict, existing output, source/output alias,
duplicate REPLACE and value-bearing REPLACE each returned 10, created no
output and retained the original source hash.

The official AmigaOS 3.2 Default Icons editor opened the baseline, corrected,
parent, root and length-variant databases. It retained the expected FLAC
sibling order, showed the parent with an empty rule list after its rules were
shortened to END, and displayed the corrected rule as `Contains "fLaC"` at
offset 10. The longer FLAC record displayed at offset 0 and the restored
database reopened with the original rule and offset. The implicit `project`
root is not exposed as a selectable entry by this editor, so the root result
was verified by successful opening, unchanged visible hierarchy, native JSON
and exact bytes rather than by selecting a root rule gadget.

The 23 November follow-up completed the previously missing official-editor
round trip with Amigent 1.5.0. The corrected generated database was saved as
`gui-saveas-20261123.prefs` in the same verified disposable output drawer,
without selecting Save or Use, then the editor was quit and the saved file was
reopened. FLAC remained below `sound`, after `wav`, and the corrected rule
still showed offset 10. The 2,776-byte downloaded Save As output has SHA-256
`6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6`; it is
byte-identical to the corrected input. Full JSON exports are also
byte-identical, preserving all 125 type names, ordering, parent relationships,
recognition actions and raw operands.

The reported Advanced Settings overlap occurs with both the original
unmodified database and the corrected DefIconsCLI-generated database on the
current 640x480 Workbench screen. The Advanced Settings button begins over the
bottom portion of the filetype list, independent of recognition content. The
editor window exposes no size gadget, so resizing is not supported. Captures
are retained as `deficons-original-overlap-20261123.png`,
`deficons-generated-overlap-20261123.png` and
`deficons-generated-flac-rules-overlap-20261123.png` under
`test-output\replace-validation-20261123`. This is classified as an existing
AmigaOS 3.2 Default Icons editor layout issue, not a DefIconsCLI database
defect.

The validation matrix is:

| Test | Host | Native | Byte comparison | Editor |
|---|---|---|---|---|
| FLAC identical replacement | PASS | PASS | PASS | PASS |
| FLAC corrected replacement | PASS | PASS | PASS | PASS |
| FLAC restoration | PASS | PASS | PASS | PASS |
| Parent replacement | PASS | PASS | PASS | PASS |
| Parent restoration | PASS | PASS | PASS | Open not repeated |
| Root replacement | PASS | PASS | PASS | File/hierarchy PASS; root rule UI unavailable |
| Root restoration | PASS | PASS | PASS | Open not repeated |
| Equal-length replacement | PASS | PASS | PASS | PASS |
| Shorter replacement | PASS | PASS | PASS | PASS |
| Longer replacement | PASS | PASS | PASS | PASS |
| Failure-path tests | PASS | PASS | N/A | N/A |
| Editor Save As and reopen | N/A | PASS | Byte-identical | PASS |
| Downloaded Save As JSON verification | PASS | PASS | JSON-identical | PASS |

The complete manifest, native files, JSON exports and editor captures remain
under `test-output\replace-validation-20261123`. No installed preferences,
default icons, assignments, startup files or emulator configuration were
changed. The 0.6.0 REPLACE milestone is complete for practical use: native
commands, byte-equivalence, restoration, hierarchy, editor-open and Save As
criteria all passed. The official editor does not expose the implicit root
rule for visual selection, but the modified root file opened with the correct
hierarchy and its changed action was independently verified by native JSON and
exact host/native bytes. Official-editor compatibility testing is now
complete for the requested generated-database matrix.

## Experimental lossless database serialization

On 19 November 2026, an experimental serializer was added as a separate
module. It is now linked into the production executable for offline
`IMPORT JSON` output, but provides no installed-preferences operation.
`deficons_parse_database` retains an owned copy of
the validated hunk plus per-type raw record and hierarchy-transition ranges.
`deficons_serialize` reconstructs framing from these ranges, recalculates hunk
longword counts, and never changes operand bytes.

The host round-trip test reproduces `tests\DefIconsSetting` as 2,752 identical
bytes. Both the input and generated output have SHA-256
`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`, and the
generated output reparses as the same 124 named and parented types with the
same raw action records. Synthetic tests cover nested and sibling hierarchy,
multi-level ascent, empty and binary rules, negative lengths, maximum names,
padding, and serializer bounds failures.

This is a proof of lossless reconstruction only. It does not claim that live
DefIcons preferences can be safely modified, installed, or activated. See
`docs/DEFICONS_SERIALIZER_DESIGN.md` for ownership, reference, and future
editing details.

## Read-only JSON export

On 19 November 2026, the portable streaming JSON module was linked into the
production 68000 executable as `EXPORT JSON`. The command uses the standard
database search policy or an export-only `DATABASE=<path>` argument, emits the
complete schema version 1 document to stdout, and handles partial DOS writes
and final flushing. `TYPE=<name>` additionally selects one type's portable
recognition definition. It does not open icon.library or inspect default icons.
The separate `build\deficons_export_json.exe` utility remains available for
explicit host-side input/output files.

The schema version 1 document preserves all 124 fixture types in source order,
their parent indexes, generation, absolute offsets, raw records, hierarchy
transitions, every opcode and raw operand byte, decoded verified fields, and an
explicit `ACT_END` rule. Deterministic output was checked for the original
database and a serializer-generated byte-identical database. Export itself
does not import JSON or write preferences and does not claim full
recognition-evaluation compatibility. See
`docs/DEFICONS_JSON_EXPORT_DESIGN.md`.

Targeted output uses format `DefIconsType`, retaining the exact type and parent
spelling, ordered actions, opcode numbers, raw operand bytes, supported decoded
fields, and `END`. It deliberately excludes database offsets, indexes,
record/transition data, source paths, and icon associations. Parents and
descendants are not recursively exported. Lookup uses the existing ASCII
case-insensitive policy and rejects case-only ambiguity before writing JSON.

## Production JSON import validation

On 19 November 2026, a portable `DefIconsType` importer and host validator were
added as an importer and read-only host validator. The importer is linked into
the production Amiga executable and used by `IMPORT JSON`. It strictly
validates schema version 1, duplicate and
unsupported properties, all supported opcode operand layouts and decoded
fields, action sequence structure, UTF-8, sizes and integer ranges.
`rawOperandsHex` is authoritative, so reconstructed binary records are
accepted only when every accompanying decoded field agrees.

The real `tests\fixtures\flac.json` fixture imports as a 24-byte record:

```text
666C61630001000004664C61430705233F2E666C61630000
```

All 124 portable definitions exported from the archived database reconstruct
their original parser-owned records exactly. See
`docs/DEFICONS_JSON_IMPORT_DESIGN.md` for ownership, limits, sequence policy,
tests and future merge requirements.

## Offline positioned merge

On 19 November 2026, a portable hierarchy-aware merge module and safe Windows
host utility were added. The production executable now links the merge module.
Version 0.5.1 generalizes merge placement to FIRST, LAST, BEFORE and AFTER.
It uses the parser and importer for validation, preserves each existing raw
type record, regenerates depth-first transitions, serializes through the
existing hunk serializer, reparses the result, and compares every original
record and parent relationship.

The real `tests\fixtures\flac.json` definition was inserted below `sound` in
the archived `tests\DefIconsSetting`:

- Original: 2,752 bytes, 124 types,
  SHA-256 `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
- Merged: 2,776 bytes, 125 types,
  SHA-256 `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
- All 124 original records and parent relationships are unchanged.
- `flac` follows `wav` and precedes `picture`.
- The upward transition after `wav` moves to after `flac`; no other original
  transition sequence changes.

The full original and merged JSON exports contain 124 and 125 types
respectively. Comparisons report no removed or changed existing type and one
added type. Output safety covers aliases, existing files, `ENV:`/`ENVARC:`,
temporary writes, and no output on failure. See
`docs/DEFICONS_MERGE_DESIGN.md`. The production command leaves live
preferences and icon files unchanged.

The merged preferences and production parser were transferred to the new
`RAM:DefIconsMergeTest/` drawer on the real Amiga at `192.168.0.86`. The
downloaded upload retained the exact 2,776-byte source and SHA-256. The
production 68000 executable exported the merged database with return code 0.
Windows and Amiga JSON outputs were byte-identical at 108,732 bytes, SHA-256
`31242449fa84b503be161248e6385d7fb2d9fbefb68b61cba1a664ede62aa960`.
The file remains at `RAM:DefIconsMergeTest/deficons-with-flac.prefs` for the
user's manual graphical check. Graphical editor success is not claimed.

### 0.5.1 positioned-import integration

On 20 November 2026, the complete host suite passed and VBCC produced a
103,184-byte 68000 executable with SHA-256
`f39996062285e2e5a7c8b28899e6191e3ecc6f0738b2ab3a92aac873b9436bef`.
Synthetic tests cover first/middle/last siblings, childless parents,
case-insensitive references, complete descendant subtrees, and all specified
reference rejection classes.

Native WinUAE/AmigaOS 3.2 testing used the disposable disk-backed workspace
`Work:DefIconsCLI-Position-20261120-1435`. Default, explicit LAST, FIRST,
BEFORE `wav`, and AFTER `mp2` all returned 0 and produced 2,776-byte databases.
Their downloaded bytes matched host outputs exactly:

- Default and LAST:
  `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
- FIRST:
  `ab86962db61fdc50073a37b1d44c282daf82bdfc02feaf8f47f9fd3962fd4bbd`.
- BEFORE `wav`:
  `90c718cb683ff9f3c0231e0c13fd22c5d7dcf696d014c908bf8738fc055f1b97`.
- AFTER `mp2`:
  `d2727bfe09e703a7674f12d84a27ea4588d16e243eeb151597b8f7d88c798d6e`.

Deleting FLAC from each positioned output returned the original 2,752-byte
database with its original SHA-256. A subsequent original-definition reimport
with BEFORE `wav` matched the earlier BEFORE output byte-for-byte. The corrected
fixture retained that parent/position, exported its MATCH offset as 10, and
changed no unrelated raw record or parent.

Native negative tests rejected a missing reference, a foreign-parent reference,
conflicting and duplicate modes, a missing value, existing output, ENV/ENVARC
spellings, and physical ENV:/ENVARC: aliases without creating output.

The official editor independently showed:

- Original: `8svx ... wav`, with FLAC absent.
- FIRST: `flac, 8svx, mp3...`.
- LAST: `wav, flac`.
- BEFORE `wav`: `voc, flac, wav`.
- AFTER `mp2`: `mp2, flac, hsnd`.
- Restored definition: the recorded BEFORE position was restored.
- Corrected definition: the same position, `Contains "fLaC"` at offset 10.
- Delete output: FLAC absent and the complete original sibling order restored.

Save As was attempted only into the verified disposable output drawer. The
unique `gui-saveas-20261120.prefs` filename was visually inspected, saved and
reopened in the editor. Download and CLI/host comparison of that file remained
blocked because the command/file-transfer endpoint refused connections after
the daemon restart even though normal Intuition input remained available.
The editor was closed through Project/Quit; no Save or Use action was selected.

During the initial GUI continuation, the command/control connection failed
while WinUAE remained running. The session resumed from existing disk-backed
outputs without repeating completed native tests, using Workbench Execute
Command and normal GUI requesters as verified fallbacks. This event is logged
separately in `docs/AMIGENT_RELIABILITY_LOG.md` and is not classified as a
DefIconsCLI crash. The 300-cycle disk-backed resource test remains incomplete.

## Historical format compatibility

Eight retained preferences databases from AmigaOS, AROS, DefIcons 4.4,
NewIcons 4, and Scalos are covered by the host compatibility walker. They
confirm the current production parser accepts the AmigaOS 3.2 fixture and
expose duplicate type names and additional opcodes in the rejected historical
formats without changing production parsing behavior. See
`docs/DEFICONS_FORMAT_COMPATIBILITY.md` for the byte-level findings, fixture
inventory, and limitations.

## Priority 4 icon and configuration compatibility

On 23 November 2026 the existing 29-icon fixture collection was inspected
without changing any source bytes. The retained
`test-output/icon-format-manifest.json` now identifies 17 classic planar
icons, 10 AmigaOS GlowIcon/ColorIcon `FORM/ICON` icons, and 2 NewIcons icons.
All 29 classifications are marked high-confidence and include the detection
signature, normal/selected-image presence, size, hash, Workbench type, Default
Tool and ToolTypes count. No unclassified fixture remains. The reusable
`make test-icon-format-manifest` target validates fixture hashes and regenerates
the manifest.

One representative of each format passed the 68000 native icon harness on the
verified WinUAE target with `icon.library` 47:

- Classic planar: `OS1.3/Prefs.info`.
- NewIcons: `Newicons/Apps.info`.
- GlowIcon/ColorIcon: `ColorIcons/AmigaMail.info`.

For all three, `CLONEICON` produced byte-identical files and the original
source stayed unchanged. `SETTOOL`, `SETICON` replacement, `SETICON USESOURCE`,
and independent active/persistent `SAVE` all reopened successfully with the
expected type, stack, Default Tool and ToolTypes. The native harness compares
the complete extended IFF tail for GlowIcon/ColorIcon output rather than
inferring preservation from planar `GetDiskObject()` images. Downloaded
Windows-side results confirmed byte-identical NewIcons ToolType artwork and
byte-identical GlowIcon `FORM/ICON` tails. NewIcons and GlowIcon artwork is
therefore preserved by the installed `icon.library` for the tested cases.
SETICON's serialized container bytes need not match its source; that is not
used as its preservation criterion.

The existing host resolver, clone and mutation suites cover independent active
and persistent roots, APPLY-only active writes, SAVE to both roots, replacement
backups, aliased destinations, source/destination aliases, missing ancestors,
missing and existing icons, inaccessible roots, unresolved physical paths,
fallback icons and partial SAVE. A small injectable database-search helper now
has focused coverage for ENV, ENVARC, the `SYS:Prefs/Env-Archive` fallback, no
available database and explicit `DATABASE` precedence. Main-list/export,
IMPORT and DELETE use this shared candidate ordering.

The eight historical database fixtures and malformed-input variants continue
to pass their compatibility boundaries: only the intended AmigaOS 3.2 fixture
is accepted by the production parser; unsupported layouts, duplicate names,
unknown actions and malformed hierarchies are rejected cleanly. No production
parser expansion was needed.

Priority 4 is complete for practical DefIconsCLI use. The ENV/ENVARC tests
exercise root layouts through backend interfaces; they do not claim to
reproduce every AmigaOS 3.2 RAM-handler lazy-loading behavior. Native format
coverage is representative rather than exhaustive, and classifications
describe the actual retained payload signatures rather than filename
categories.

## Production offline JSON import

Production syntax is:

```text
DefIconsCLI IMPORT JSON FILE=<json-file> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> DATABASE=<source-prefs-file> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> FIRST OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> BEFORE=<type> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> AFTER=<type> OUTPUT=<new-prefs-file>
```

Without `DATABASE`, selection matches `EXPORT JSON`: `ENV:deficons.prefs`,
`ENVARC:deficons.prefs`, then `SYS:Prefs/Env-Archive/deficons.prefs`. JSON and
database validation finish before output creation. Existing output, source and
JSON aliases, `ENV:`/`ENVARC:` destinations, their physical assignment aliases,
and the known installed `deficons.prefs` paths are refused. There is no
overwrite option.

The command defaults to LAST-child insertion. BEFORE and AFTER accept only an
unambiguous immediate sibling of the imported definition's parent and preserve
complete descendant subtrees. It serializes and reparses the complete output,
then writes and verifies all bytes in a unique temporary
directory before rename. It reports return code 0 only after final
verification. Classic AmigaDOS has no exclusive final-name create primitive,
so filesystem-wide atomicity is not claimed.

## Production offline leaf deletion

Version 0.5.0 adds:

```text
DefIconsCLI DELETE TYPE=<name> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> DATABASE=<source-prefs-file> OUTPUT=<new-prefs-file>
```

The command uses the existing database selection order when `DATABASE` is
omitted. ASCII case-insensitive lookup rejects ambiguous names. Only leaves
may be removed; nonexistent types and a deletion that would leave an empty
database fail without output. Descendants are never removed or promoted.

The deletion operation shares the merge module's hierarchy-transition
reconstruction and parser-owned raw records. It rebuilds parent indexes and
transitions after removing the leaf, recalculates hunk framing through the
existing serializer, reparses the candidate, then verifies the type count,
absence, order, every retained raw record, and every parent relationship.
The 80-character AmigaOS 3.2 editor compatibility check runs before output.

The command reuses IMPORT JSON's output guard and staged write/readback/
rename/readback path. It rejects existing outputs, source aliases,
`ENV:`/`ENVARC:` destinations and their physical aliases, and known installed
preferences paths. It never writes installed preferences or default icon
files and does not require `icon.library`. The sole remaining type cannot be
deleted; an empty serialized database is not assumed valid.

`make test` passed after implementation. The host regression suite verified
first/middle/last sibling removal, a deep leaf followed by a multi-level
ascent, root-level and only-child leaf deletion, case-insensitive lookup,
parent/missing/ambiguous/empty-result rejection, and byte preservation. The
archived FLAC sequence verified that import/delete reproduces the original
2,752-byte/124-type fixture exactly and import/delete/reimport reproduces the
2,776-byte merged fixture exactly.

The 68000 executable grew from 57,692 to 88,072 bytes, an increase of
30,380 bytes. The VBCC 68000 build linked without warnings. `make test` and
the targeted JSON, import, merge and Amiga module targets passed.

Real-Amiga production validation ran at `192.168.0.86` in
`RAM:DefIconsImportTest20261119/`:

- Explicit and default-source imports both returned 0 and produced 2,776-byte
  files with SHA-256
  `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
- Both outputs were byte-identical to the Windows reference. All 124 original
  records remained unchanged and `flac` was the last `sound` child.
- Duplicate import, existing output, database alias, JSON alias, logical
  `ENV:` output and physical ENV assignment-alias output returned 10 without
  creating the attempted output.
- The 2,752-byte source retained SHA-256
  `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`; the
  644-byte JSON retained SHA-256
  `a5063a9683ee486a647b3e63cca84ef5d0900cd8527bc889a11dab6c40168a59`.
- Production export generated 108,732 JSON bytes, byte-identical to the host
  reference with SHA-256
  `31242449fa84b503be161248e6385d7fb2d9fbefb68b61cba1a664ede62aa960`.
  The milestone text's earlier expected value is only 62 hexadecimal digits.

The final database remains at
`RAM:DefIconsImportTest20261119/merged-final.prefs`. No GUI activation or Save
was performed.

## Implemented commands

- `IMPORT JSON FILE=<json-file> [DATABASE=<path>] OUTPUT=<new-prefs-file>`:
  validate and merge one portable type into a separate absent output file.
- `EXPORT JSON [TYPE=<name>] [DATABASE=<path>]`: emit the full recognition
  database or one portable type as deterministic JSON on stdout. Without
  `DATABASE`, input selection is ENV, ENVARC, then the SYS archive.
- `LIST [DATABASE=<path>]`: hierarchy in source order, with total.
- `LIST FLAT [DATABASE=<path>]`: one type name per line, without a header or total.
- `LIST VERBOSE [DATABASE=<path>]`: parent, one-based generation, and child status.
- `LIST ICONS [DATABASE=<path>]`: persistent result per type, including status, source,
  logical/physical path, numeric Workbench icon type, and Default Tool.
  Active state is explicitly `NOT INSPECTED`.
- `LIST INHERITED [DATABASE=<path>]`: persistent-scope types without a verified direct saved
  icon, including inherited/fallback/missing/error details and a count.
- `INFO TYPE=<name> [DATABASE=<path>]`: hierarchy information and active/persistent results.
- `CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]`: clone the nearest usable
  ancestor icon, or the documented generic fallback, to
  `def_<requested-type>.info`. Omitted mode means DRYRUN.
- `SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]`:
  install a supplied complete `.info` DiskObject. Omitted mode means DRYRUN.
- `SETTOOL TYPE=<name> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]`: change
  only Default Tool and create a dedicated icon for inherited types.

All read-only database-inspection commands now use the same exact-path
policy. With no `DATABASE`, selection remains
`ENV:deficons.prefs`, then `ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`. With `DATABASE`, only that bounded
path is read and parsed; missing, unreadable or malformed input does not fall
back to the installed configuration. `LIST FLAT` remains name-only. Other
successful read-only output identifies the selected source. For `LIST ICONS`,
`LIST INHERITED`, `INFO`, and `CHECK`, the recognition hierarchy comes from
the selected database while icon probes retain the established persistent and
active icon-inventory policies and avoid unnecessary `ENV:` materialisation.

Host regressions now build offline variants with an additional type, a deleted
type and a replaced recognition record. They verify selected-database lookup
and exercise LIST, LIST ICONS, LIST INHERITED and INFO on the selected
hierarchy. Database-search tests also verify that an unavailable explicit
path is attempted once and never triggers installed-database fallback.

`CLONEICON`, `SETICON`, and `SETTOOL` deliberately continue to reject
`DATABASE`. Their DRYRUN/APPLY/SAVE contracts may alter active or archived
icons, so accepting an offline recognition definition could accidentally
apply a hierarchy that is not installed. A future extension needs a separate
choice and confirmation model for disposable versus installed icon targets;
it must not be inferred automatically from read-only inspection support.

Command names, list modes, and type names use ASCII case-insensitive matching.
Case-only ambiguous type names are rejected. Normal output goes to stdout and
diagnostics to stderr. Return codes remain 0 for success, 5 for an empty
parsed tree, 10 for invalid arguments or errors, and 20 for allocation
failure.

`CLONEICON` returns 0 for successful DRYRUN/APPLY/SAVE, 10 for invalid type,
existing destination, inaccessible path, invalid or missing source, I/O
failure, or partial SAVE, and 20 for insufficient memory.

`SETICON` and `SETTOOL` return 0 for a completed plan or write, 10 for
validation, no-REPLACE, backup, write, verification, rollback, or partial
SAVE errors, and 20 for insufficient memory. A missing SETTOOL program is a
warning and does not prevent association. Mutation requires icon.library v44+
for `PutIconTagList`; older versions are rejected before calling that vector.

## CLONEICON safety contract

- The destination type is resolved from the parsed database and must not
  already have a direct icon in either active or persistent storage.
- The source is selected from the nearest ancestor; the existing
  `def_project.info`/`def_tool.info` fallback policy is used only when no
  ancestor source is available. The destination uses the requested type name.
- DRYRUN previews the SAVE destinations and performs no file writes.
  APPLY reads the active source scope and writes only the active target.
  SAVE reads the persistent source scope, creates the persistent target first,
  then activates it in ENV. Both destination paths must be accessible and
  distinct; inaccessible or aliased paths are refused.
- The source icon is validated with `icon.library`, but copying uses raw DOS
  bytes. All `.info` file contents, including artwork, Default Tool, ToolTypes,
  and embedded formats, are preserved. Protection bits, comments, and
  timestamps are not preserved.
- A unique temporary directory is created beside each target. Writes are
  bounded and checked, temporary bytes and committed bytes are compared
  against the source, and the final same-volume rename refuses existing
  destinations on the tested RAM filesystem. AmigaDOS has no exclusive
  `MODE_NEWFILE` primitive; creating the private temporary directory and
  relying on non-overwriting Rename is the guarded strategy. Filesystem-wide
  atomicity against concurrent external writers is not guaranteed.
- A completed persistent stage is retained if active activation fails and is
  reported as partial; it is not silently rolled back.

## SETICON / SETTOOL safety contract

- Both commands validate the parsed type, check active and persistent target
  paths, canonicalize roots, and refuse aliased active/persistent targets.
- Existing target icons require explicit `REPLACE`. Before replacement, the
  backend creates a unique sibling backup directory, copies the previous
  `.info` to `original.info`, and verifies byte equality. Backups remain after
  success and their paths are printed.
- The new DiskObject is written by `PutIconTagList` into a unique temporary
  directory with `ICONPUTA_PreserveOldIconImages=TRUE`, loaded again for
  verification of loadability and Default Tool, then renamed into place. The
  disposable hardware harness additionally compares icon type, stack size,
  ToolTypes, and available normal/selected planar artwork. Production does
  not independently compare every metadata field. A failed stage restores
  the prior target when safe; rollback errors are diagnostics and return
  nonzero.
- `SETICON` never writes the supplied source. `PRESERVETOOL` is the default:
  preserve each direct destination's own Default Tool, or use that scope's
  effective inherited Default Tool when creating a child. APPLY only selects
  the active scope. `USESOURCE` keeps
  the supplied DiskObject's Default Tool and ToolTypes.
- `SETTOOL` loads the existing effective DiskObject, changes only its
  Default Tool, and serializes a dedicated child icon for inherited types.
  `GetDiskObject` / `PutIconTagList` semantically preserve icon type, stack
  size, ToolTypes, and normal/selected artwork; byte identity is not promised.
- APPLY targets only `ENV:Sys`. SAVE writes `ENVARC:Sys` first, then `ENV:Sys`;
  an incomplete second stage is explicitly PARTIAL and returns 10. Recovery
  uses the retained path printed for each completed replacement.
- DRYRUN does not invoke the mutation writer. Resolver reads through an
  on-demand ENV handler can still materialize the accessed icon in the active
  RAM cache; this is an OS lookup side effect, not a CLI mutation write.
- `CLONEICON` remains create-only and refuses every existing destination.

## Resolution rules and guarantees

- ACTIVE requests `ENV:Sys/def_<type>.info`.
- PERSISTENT requests `ENVARC:Sys/def_<type>.info`.
- If a requested icon root is unavailable, lookup retries
  `SYS:Prefs/Env-Archive/Sys/` and marks the result as a persistent fallback.
- Each scope is resolved independently, using direct type then nearest
  ancestor from the parser's parent indexes.
- `NameFromLock` is used to establish the physical path reached by DOS
  assigns. The logical candidate and actual physical path/scope are reported
  separately; an active path may resolve to a persistent physical file.
- `LIST ICONS` only resolves PERSISTENT results. It does not open every
  archived icon through `ENV:` and marks active metadata `NOT INSPECTED`.
  `INFO` explicitly requests active metadata and may trigger on-demand
  materialisation on systems whose active environment links to ENVARC.
- Persistent inventory means a direct saved icon is
  `ENVARC:Sys/def_*.info` or its `SYS:Prefs/Env-Archive/Sys/` fallback. The
  parsed `deficons.prefs` hierarchy remains the sole source of recognised
  types; icon files do not create types.
- If no type or ancestor icon exists, the CLI tries `def_project.info`, then
  `def_tool.info`, as a generic fallback in that same scope.
- `GetDiskObject()` reads icon type and Default Tool; every returned object is
  released with `FreeDiskObject()`. Empty Default Tools are reported as not
  set.
- Probe results are cached per type and scope for the duration of a command.
  Reused ancestors and fallback icons are not repeatedly decoded.
- `INFO` association comparison checks resolution status, source type,
  Workbench icon type, and Default Tool. It does not compare the logical or
  physical path, scope, file bytes, ToolTypes, stack size, or image data.
  Missing, error, and fallback-backed results are not comparable.

Status meanings are:

- `OWN`: the requested type has a usable direct icon.
- `INHERITED`: the nearest ancestor has a usable icon.
- `FALLBACK`: no type or ancestor icon exists; the CLI generic fallback was
  found.
- `MISSING`: no usable direct, ancestor, or fallback icon was found in the
  requested inventory. It is not a claim that the active environment cannot
  provide an on-demand icon.
- `ERROR`: access, physical-path provenance, or icon.library inspection
  failed, so no reliable result is claimed.

The `def_project`/`def_tool` fallback is a filesystem-derived CLI policy based
on prior iTidy2 behavior. It is not documented as Workbench's definitive
fallback for every DefIcons type. All icon results are explicitly labeled
filesystem-derived and do not prove what the running Workbench has cached or
drawn. Traditional eager-copy `ENV:` configurations remain compatible; the
archive-first commands simply avoid unnecessary active probes.

## Design and source

- `src/main.c`: AmigaDOS arguments, database access, command dispatch, and
  return-code mapping.
- `src/deficons_import_args.c`, `src/deficons_import_args.h`: portable
  IMPORT JSON argument validation and repeated-keyword tests.
- `src/deficons_import_amiga.c`, `src/deficons_import_amiga.h`: AmigaDOS
  orchestration, protected-path checks, staged output and verification.
- `src/deficons_parser.c`, `src/deficons_parser.h`: bounded parser returning
  an ordered type array with parent indexes and structured errors; the
  optional owned database representation retains raw records for lossless
  serialization.
- `src/deficons_serializer.c`, `src/deficons_serializer.h`: host-tested
  two-pass serializer used by the production offline merge.
- `src/deficons_json.c`, `src/deficons_json.h`: portable callback-based
  deterministic streaming JSON export with raw binary preservation.
- `src/deficons_json_import.c`, `src/deficons_json_import.h`: bounded
  importer with strict schema/action validation and record reconstruction.
- `src/deficons_merge.c`, `src/deficons_merge.h`: hierarchy-aware
  LAST-child merge with raw-record preservation and generated transitions.
- `src/deficons_export_json.c`: Windows-host file utility for explicit
  read-only JSON export.
- `src/deficons_validate_json.c`: Windows-host read-only import validation
  utility with optional reconstructed-record hexadecimal output.
- `src/deficons_merge_json.c`: Windows-host offline merge utility with staged,
  alias-checked output.
- `src/deficons_types.h`: type names, parents, generations, child flags, and
  parser limits.
- `src/icon_resolver.c`, `src/icon_resolver.h`: scope-independent traversal,
  caching, fallback policy, and result classifications.
- `src/icon_resolver_amiga.c`, `src/icon_resolver_amiga.h`: DOS path
  provenance and `icon.library` metadata adapter.
- `src/icon_clone.c`, `src/icon_clone.h`: clone preflight, source selection,
  scope policy, alias refusal, and per-stage reporting.
- `src/icon_clone_amiga.c`, `src/icon_clone_amiga.h`: staged byte-copy
  backend plus icon.library staging, verified backups, replacement, and
  rollback using DOS file operations and same-volume rename.
- `src/icon_mutation.c`, `src/icon_mutation.h`: SETICON/SETTOOL preflight,
  inheritance selection, policy handling, alias checks, and stage reporting.
- `src/commands.c`, `src/commands.h`: output formatting.
- `tests/test_parser.c`: host parser fixtures.
- `tests/test_serializer.c`: archived byte/SHA-256 round trip and synthetic
  hierarchy, action, and bounds fixtures.
- `tests/test_json.c`, `tests/test_json.py`: exporter determinism, serializer
  equivalence, output errors, standard JSON parsing, opcode fields, and CLI
  safety/failure cases.
- `tests/test_json_import.c`, `tests/test_json_import.py`: exact FLAC and all
  archived record reconstruction, every supported opcode, strict malformed
  input rejection, ownership, and validator CLI coverage.
- `tests/test_merge.c`, `tests/test_merge.py`: real FLAC insertion, preservation,
  hierarchy-shape coverage, limits and failures, JSON comparison, and output
  safety.
- `tests/test_import_args.c`: production IMPORT JSON argument validation.
- `tests/test_format_compatibility.c`: eight-fixture structural compatibility
  walk and corruption checks.
- `tests/test_icon_resolver.c`: host resolver fixtures.
- `tests/test_icon_clone.c`: host clone-state and failure-injection fixtures.
- `tests/test_icon_mutation.c`: host policy, alias, replacement, warning, and
  partial-SAVE fixtures.
- `tests/test_icon_clone_amiga.c`: disposable Amiga copy-backend harness.

The parser adapts the hierarchy and known action layout handled by
iTidy2's `src/deficons/deficons_parser.c`, but uses no iTidy2 allocator,
logging, or GUI-owned globals.

Accepted input is one Amiga hunk containing a single `HUNK_DATA` or
`HUNK_CODE` segment followed by `HUNK_END`. Known rule payloads are skipped;
unknown actions and unsupported framing are rejected. Duplicate exact names,
non-ASCII/control characters, invalid hierarchy transitions, and non-zero
bytes after the type-list terminator remain errors. Limits are 128 KiB per
database, 512 types, 128 generations, and 255 bytes per type name.

## Build and host tests

The standalone Windows-hosted build uses VBCC's `+aos68k` configuration,
`-cpu=68000`, `-O2`, `-size`, and `-final`, with the configured Amiga runtime
and auto-library support. GNU make is required; GCC is used for host tests.

From `DefIconsCLI/`:

```text
make
make test
make test-amiga-clone
make test-amiga-icon-formats
make test-sample SAMPLE=C:\Amiga\Workbench\Prefs\Env-Archive\deficons.prefs
make clean
```

`make test` passes the parser, resolver/command, clone, and mutation fixtures.
Clone
cases cover dry-run without writes, APPLY, SAVE with byte equality, nearest
and deep ancestor selection, generic fallback, existing active and persistent
destinations, inaccessible paths, missing/invalid sources, destination
aliases, allocation failures, and partial SAVE after a simulated second-stage
failure. The byte fixture includes Default Tool and ToolTypes markers to
detect any content change. The archived database sample is still expected to
parse as 124 types.

The v0.4.0 VBCC cross-build succeeded on the Windows host for a 68000 target.
`make test-amiga-clone` builds the combined disposable clone and mutation
harness; the real hardware result is recorded below.

## Amiga integration test record

### v0.5.0 Amigent / WinUAE offline DELETE and editor verification

The production 68000 executable was exercised on the configured WinUAE target
using only copies in `RAM:DefIconsDeleteTest20261120A/`. The source databases
were not modified, and no installed preferences, assignments, icons, startup
files, or guest memory were changed.

- A 50-command DELETE sequence completed: 30 ordinary leaf deletions and 10
  import/delete round trips succeeded with hierarchy and output verification;
  5 parent deletions and 5 missing-type deletions were refused. Ten imports
  produced 125-type databases before the following DELETE. Direct checks of
  the two refusal cases returned 10. The loop outputs were removed after each
  success; no failed output remained.
- The 2,776-byte merged input retained SHA-256
  `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
  The original and no-FLAC inputs retained the 2,752-byte fixture hash
  `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
  Standalone warmup and post-stress DELETE outputs also matched that original
  fixture hash byte-for-byte.
- The official DefIcons preferences editor was launched directly from
  `DH0:Prefs/DefIcons`. The original had no FLAC;
  merged and reimported databases showed it under `sound`; the deleted
  database did not; and the corrected rule displayed offset 10. No Save or
  Use control was selected. Save As was canceled because the requester still
  contained an unintended filename and safe replacement could not be
  confirmed. Project/Quit closed the editor without a prompt or error.
- This WinUAE run did not test output protection through physical ENV/ENVARC
  assignment aliases.
- The editor left Workbench visible. WinUAE remained running with
  `screen_paused: 0`; no Software Failure requester or guru alert was
  reported.
- The resource comparison is inconclusive, not a leak-test pass. Task count
  remained 38 and `icon.library` remained open count 9. Fast RAM changed by
  `-60.8 KB` from the pre-test snapshot, then recovered `+16.5 KB` after
  deleting the stress script and output. A residual `-44.3 KB` remained while
  Amigent retained three new job outputs (2,671, 11,533, and 26,711 bytes).
  The remaining delta cannot be separated from Amigent's job-output storage
  and normal system activity. The test script and its generated preference
  files were removed; Amigent job history was preserved.

### Historical emulator v0.3.0 clone tests

The following results are retained from the earlier emulator test run and are
not evidence for the current real hardware. They were obtained on the prior
WinUAE target at `192.168.0.86`, which must no longer be used.

- The 68000 executable and `test_icon_clone_amiga` harness were cross-built
  with VBCC (`+aos68k`, `-cpu=68000`) without warnings.
- After the Amiga restart restored the assigns, the production command
  `CLONEICON TYPE=zip DRYRUN` returned 0. It selected `archive` from the
  persistent scope, reported both `ENV:Sys/def_zip.info` and
  `ENVARC:Sys/def_zip.info` as absent, and made no changes.
- The earlier Amigent harness copied
  `SYS:Prefs/Env-Archive/Sys/def_archive.info` into the historical disposable
  `RAM:DefIconsCLICloneTest/` path, verified the contents and refused a second
  copy. This path/result is superseded by the isolated-root harness below.
- The updated Amiga smoke script returned 0. All 13 command/return-code
  checks passed, including inherited-type DRYRUN and conflicting-mode
  rejection; no `FAIL:` lines were present.
- No APPLY or SAVE was run against the emulator's `ENV:Sys` or `ENVARC:Sys`.

### Assignment-loss investigation

The preserved Amigent execution history records the following sequence on
18 November, in UTC:

- 15:29:59: the v0.2.1 smoke script ran from the build directory, read
  `ENV:deficons.prefs`, and reported persistent icon results.
- 15:30:02: `Assign ENV:` returned 0 with no output.
- 15:30:07: `Assign ENVARC:` returned 0 with no output.
- 15:30:41: `MakeDir ENVARC:DefIconsCLI-CloneProbe-20261118` failed with
  "device (or volume) is not mounted". It did not create the directory.
- 15:30:44: `List ENV:` failed with the same device error.
- 15:30:52: `Assign` showed both assignments missing, while RAM Disk and
  Workbench were mounted. Subsequent listings of their physical `Sys`
  directories succeeded.

An `Assign` command with only a name cancels that assignment; the two
commands above are the likely direct cause of this recorded loss, not
read-only queries. Use `Assign` or `Assign <name>: EXISTS` to inspect
assignments. Amigent executed the supplied commands; there is no evidence
that its execution mechanism independently removed them. The initial v0.2.0
loss and any failure after the later 13-test run are not explained by this
record. Amigent status reported a further restart before the current
investigation; the present assign list and root listings show both available,
but cannot establish the state before that restart.

The smoke script sets shell-local `TESTRC` and `FAILAT` but contains no
`Assign`, directory-change, or write-mode clone command. Its `INFO` commands
can materialise archived icons in the active RAM environment. The disposable
backend harness creates and removes files under its dedicated RAM directory.
The host clone tests verify that rejected preflights do not invoke the copy
backend; they cannot prove that ENV handler lookups have no side effects or
that aliases through all filesystem link types are detected.

APPLY now canonicalizes both destinations before writing, as SAVE already
did. Host fixtures cover aliased and unresolved destinations without invoking
the copy backend. Database, resolver-root and clone-backend failures now
include DOS operation, path, error code and fallback context where available;
this is not yet a complete diagnostic audit of every failure branch.
A read-only Amiga probe against a nonexistent RAM directory verified the
clone backend's `Lock` diagnostic without creating an icon.

### Real hardware v0.2.1 baseline and v0.3.0 validation

**Machine:** Amigent target `192.168.11.195`; AmigaOS 3.2, Kickstart 47.111,
Workbench 47.5, 68040 with 68882, and `icon.library` 47.5. `ENV:` exists and
maps to `RAM Disk:ENV`; `ENVARC:` exists and maps to
`Workbench:Prefs/Env-Archive`. Both were checked using safe `Assign <name>:
EXISTS` queries. Bare `Assign` was used only to list assignments. The active
database `ENV:deficons.prefs` was readable; no parser compatibility defect
was found. `ENVARC:Sys` contains the persistent type icons. Before explicit
active inspection, `ENV:Sys` contained no DefIcons type icons.

The untouched v0.2.1 parent revision was built with VBCC (`+aos68k`,
`-cpu=68000`) before implementation testing. Its 26,032-byte executable was
uploaded with Amigent's direct file-transfer tool, downloaded back, and
verified byte-for-byte by matching SHA-256
`F8894FF8667D86D571557C775E264A30D7A6BCF31C6EFAB4008DA79F822E3CDB`.
All required baseline commands returned 0 against `ENV:deficons.prefs`:
`LIST`, `LIST FLAT`, `LIST VERBOSE`, `LIST ICONS`, `LIST INHERITED`, and
`INFO TYPE=lharc`. The actual inventory was 124 recognized types, 27 direct
persistent icons (`OWN`), 97 inherited icons, and zero fallback, missing, or
error results. `LIST ICONS` reported `ACTIVE=NOT INSPECTED` and did not add
entries to `ENV:Sys`. A separate v0.3.0 hardware probe listed `ENV:Sys`
immediately before and after standalone `LIST ICONS`; it returned 0 and the
directory was unchanged, confirming archive-first listing does not
materialise additional icons on this machine.

`INFO TYPE=lharc` returned 0 and found parent `archive` at generation 3.
Both active and persistent resolution loaded icon type 4 with Default Tool
`Workbench:Utilities/Voodoo-X/Voodoo-X`. The explicit active read resolved to
`RAM Disk:ENV/sys/def_archive.info`; the persistent file was
`Workbench:Prefs/Env-Archive/Sys/def_archive.info`. The active access
materialised `def_archive.info` in the RAM environment. This validates the
read path on this machine but does not establish that its ENV/ENVARC relation
is the same external hardlink described by the earlier Startup-Sequence.

The production v0.3.0 executable (37,148 bytes; SHA-256
`5965A0949AC7A8DC4EAAB77EEFF372F89B8FF7FF8752BE65C5C5F7FF2DD05DDE`) and
the final Amiga harness (27,320 bytes; SHA-256
`AB60EA25CA46FD61673EFC0310B95049BD8203A0F2D7945C37F713706397734B`) were
uploaded to the disposable `RAM:DefIconsCLITest/` staging directory. Both
were downloaded again and hash-verified. The current 13-command read-only
smoke script returned 0; all 13 return-code assertions passed with no FAIL
assertions. `CLONEICON TYPE=zip DRYRUN` independently returned 0, selected
valid persistent source `archive`, showed both live destinations absent, and
reported “Would create” / “No changes made.”

The real-hardware harness returned 0 using only its separate
`RAM:DefIconsCLITest/CloneRoots/Active/Sys` and
`RAM:DefIconsCLITest/CloneRoots/Persistent/Sys` test roots. It passed
DRYRUN-without-writes, APPLY-to-active-only, SAVE-to-both-roots, refusal of
an existing destination without changing it, exact source/destination byte
equality, and `GetDiskObject` comparisons of Default Tool and ToolTypes.
The harness refused pre-existing test roots; the tested roots were absent
before the run and its created files/directories were removed afterward.

Deployment used Amigent's direct upload/download tools; no PC drive, SSH,
FTP, credentials, or new network service was used. The smoke log was captured
in RAM and downloaded for review. The script was normalized to LF line
endings after the first `Execute` attempt rejected CRLF with an unknown
command; the LF version passed all 13 checks. `INFO TYPE=bbasic` and
`INFO TYPE=mod` during that suite materialised `def_ascii.info` and
`def_music.info` through the active environment; those access-created entries
were left untouched. The production executable was never run with APPLY or
SAVE against installed `ENV:Sys` or `ENVARC:Sys`, and no installed icon
contents were overwritten.

### Historical WinUAE v0.2.0 smoke run

The initial smoke run was performed before the user's subsequent Amiga reset.
At that time the Amigent status response reported:

- AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, CPU 68030.
- `icon.library` 47.5 (05/28/2021).
- The active `ENV:deficons.prefs` and `ENV:Sys` were unavailable; opening the
  active database returned DOS error 218. `ENVARC:deficons.prefs` and
  `ENVARC:Sys` were readable.
- The rebuilt executable selected `ENVARC:deficons.prefs` and parsed 124
  types. All 11 smoke-script command and return-code checks passed, covering
  all list modes, `INFO TYPE=lharc`, `INFO TYPE=bbasic`, `INFO TYPE=mod`,
  unknown-type handling, and invalid arguments.
- The persistent icon scan reported 27 `OWN`, 97 `INHERITED`, and zero
  `FALLBACK`, `MISSING`, or `ERROR` results.
- `INFO TYPE=mod` resolved to
  `Workbench:Prefs/Env-Archive/Sys/def_mod.info`; its ACTIVE result was
  explicitly labeled `PERSISTENT fallback`, and its persistent metadata
  matched. The `bbasic` query resolved through ancestor `ascii`.

No commands wrote icons, preferences, environment files, Default Tools, or
Workbench settings. Those ACTIVE results came from the persistent directory
and did not establish the live Workbench configuration.

### Historical WinUAE post-reset ENV: and ENVARC: listing

After the user reset the Amiga, Amigent reconnected successfully. Status
reported AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, and CPU 68030. Both
assigns and their `Sys` directories were accessible through the Amigent
directory-listing tool.

- `ENV:` listed `DefIcons.prefs` (2,752 bytes) and a `sys` directory, among
  the standard environment entries.
- `ENVARC:` listed `deficons.prefs` (2,752 bytes) and a `Sys` directory.
- The initial `ENV:Sys` listing contained `def_drawer.info`, `reaction.prefs`,
  `font.prefs`, and `screenmode.prefs`; no DefIcons type icons appeared.
- `ENVARC:Sys` contained the larger DefIcons icon set, including
  `def_project.info`, `def_mod.info`, and `def_lharc.info`.

The sparse RAM-backed `ENV:Sys` listing is consistent with the user's
explanation that larger icons and other files are kept in the disk-backed
Env-Archive to conserve Amiga RAM.

The rebuilt CLI was then run with `INFO TYPE=mod` and returned 0:

- It selected `ENV:deficons.prefs`.
- The ACTIVE result was `OWN` at
  `RAM Disk:ENV/sys/def_mod.info`; the PERSISTENT result was `OWN` at
  `Workbench:Prefs/Env-Archive/Sys/def_mod.info`.
- A subsequent `ENV:Sys` listing showed `def_mod.info` alongside
  `def_drawer.info` and the preference files.

This confirms the CLI can read the active database and recognize the actual
RAM Disk path for ACTIVE icon lookup. Its comparison line reported
`DIFFERENT` even though the displayed source type, icon type, and Default
Tool matched; that comparison result was not investigated in this test. The
full smoke suite was subsequently rerun as part of v0.2.1 verification.

### Historical WinUAE v0.2.1 archive-first integration

The Amigent status response reported AmigaOS 3.2, Kickstart 47.111,
Workbench 47.5, and CPU 68030. `Version LIBS:icon.library` returned 0 and
reported version 47.5. `ENV:Sys` and `ENVARC:Sys` were both listable; the
persistent directory contained default icons not present in the active
listing.

Read-only probes and results:

- Before the v0.2.0 `INFO TYPE=lharc` probe, `ENV:Sys` did not list
  `def_lharc.info`, while `ENVARC:Sys` did. The command returned 0, reported
  `RAM Disk:ENV/sys/def_lharc.info`, and the next `ENV:Sys` listing included
  `def_lharc.info`. This observation is consistent with the supplied design
  note's on-demand ENV/ENVARC behavior; it does not establish every RAM
  handler cache or invalidation detail.
- The rebuilt v0.2.1 `LIST ICONS` returned 0 for 124 types: 27 `OWN`, 97
  `INHERITED`, and no fallback, missing, or error results. Every row reported
  `ACTIVE=NOT INSPECTED`. It did not probe `ENV:`. The `ENV:Sys` listing
  before and after the standalone command and full smoke run was unchanged;
  no additional active icon entries were materialised by archive-first
  listing.
- `LIST INHERITED` returned 0 and listed 97 types without their own
  persistent icon. `INFO TYPE=bbasic` returned 0 and resolved through
  persistent and active ancestor `ascii`.
- `INFO TYPE=mod` returned 0. Active and persistent paths and scopes were
  different, but the selected source type, icon type, and Default Tool
  matched; the new association result was `SAME`.
- `Execute DefIconsCLI_test.script` from
  `PC:Programming/iTidy2/DefIconsCLI/build` returned 0. All 11 expected
  command return-code checks passed, including the three `INFO` commands
  when launched from the AmigaDOS script.
- `LIST ICONS` was also run directly through Amigent after the final build
  and returned 0. `Version LIBS:icon.library` returned 0 with version 47.5.

The first attempt to execute the smoke script from outside its build
directory could not find `DefIconsCLI`; rerunning from the documented build
directory succeeded. That successful script run also exposed and led to a
fix for `INFO` retaining its `ReadArgs` type-string pointer after freeing
the argument block.

No commands changed assignments, archived icons, preferences, Default
Tools, or Workbench settings. The on-demand probe did add the accessed icon
to the active RAM environment, which is an expected side effect of that
explicit test.

### v0.4.0 real-Amiga ENV/ENVARC and mutation tests

**Machine:** `192.168.11.195`; AmigaOS 3.2, Kickstart 47.111, Workbench
47.5, 68040/68882, `icon.library` 47.5. Initial status showed about 49.8 MB
free fast RAM, 1.9 MB free chip RAM, and more than 800 MB free on Workbench.
`Assign` listed assignments; `Assign ENV: EXISTS` resolved to `RAM Disk:ENV`
and `Assign ENVARC: EXISTS` to `Workbench:Prefs/Env-Archive`. No assignment
was changed. The archived icon directory was listed read-only.

A unique scratch namespace was verified absent before use:
`ENV:DefIconsCLI-SaveProbe-20261118` and
`ENVARC:DefIconsCLI-SaveProbe-20261118`. An archived text marker could not
be read through the corresponding ENV path and was not materialized. An
active-only marker did not appear in ENVARC. For a same-named marker in both
scopes, changing the archived value from `archive-shared-v1` to
`archive-shared-v2` left the active value at `active-shared-v1`. The two
assigns therefore behaved as independent storage for these paths on this
boot; both writes are required for reliable SAVE here. All four marker files
and both verified-empty scratch directories were removed. This does not
establish behavior for every filesystem link type or every ENV handler.

The 40,280-byte 68000 harness was staged at
`RAM:DefIconsCLI-v040-20261118/test_icon_clone_amiga`; its download SHA-256
matched the local build (`C0E9A255900F656C9EC998024DB49FAD968D637DB97AAAA94EA9F58A5B1792F7`).
It returned 0 and removed its `CloneRoots`. In addition to existing clone
checks, it passed inherited SETTOOL APPLY, icon type/stack/ToolTypes and
normal/selected planar artwork comparisons, SETICON refusal without
REPLACE, verified backup and Default Tool preservation, USESOURCE, SETICON
SAVE to both disposable roots, SETTOOL SAVE for a child type, and exact
source-byte comparison before/after. No installed ENVARC icon was written.

The harness's icon.library round-trip is based on the installed
`ENVARC:Sys/def_archive.info`. It confirms semantic preservation of the
planar images available in that fixture; no separate GlowIcon or NewIcons
fixture was identified. The harness verifies a new scratch icon through
`GetDiskObject`, but immediate discovery through the production resolver's
fixed ENV/ENVARC roots was not tested. No Workbench refresh or application
launch was attempted.

The v0.4.0 production binary and smoke script were transferred to a unique
RAM staging directory. The script returned 0 with all 17 checks passing,
including SETICON/SETTOOL DRYRUN and invalid-argument return codes; no APPLY
or SAVE command was run. A separate SETICON DRYRUN returned 0 and displayed
independent active and persistent Default Tools. INFO and resolver probes
can still materialize icons through an on-demand ENV handler. The production
smoke staging directory was removed after testing; the pre-existing harness
transfer directory was left untouched.

An initial harness run returned 20 after the tests had passed because a probe
deleted a shared scratch filename twice. Only two test-created snapshots and
empty test directories remained; they were listed, removed by exact path,
and the corrected rerun passed with the complete root absent afterward.

The scratch namespace investigation did not modify startup files, DefIcons
preferences, installed default icons, Default Tools, or network services.
Only the Amiga's documented direct upload/download transfer was used; no
shared PC drive, SSH, or FTP was involved.

### v0.4.0 real-Amiga icon-format collection sweep

The local `TestsIcons/test-icons` collection contained 29 `.info` files. Their
original size and SHA-256 values were recorded, then all 29 were uploaded to
the Amiga and downloaded again; every round-trip size and hash matched. The
clean run used a separate case root for each icon under
`RAM:DefIconsCLI-Formats-20261118/Sweep2-001` through `Sweep2-029`. No system
assignments or installed icons were modified.

All 29 icons loaded through `icon.library` 47.5. The reported Workbench types
were 2 disk icons, 21 drawers, 3 tools, and 3 project icons. Every case passed
SETTOOL APPLY and metadata checks, SETICON refusal without `REPLACE`,
`PRESERVETOOL` replacement and backup checks, `USESOURCE` Default Tool and
ToolTypes checks, and SETICON SAVE to both disposable roots. SETTOOL SAVE
restored the original Default Tool where one was set. All 29 CLONEICON outputs
were byte-identical to their source and loaded with matching metadata; every
original source remained byte-for-byte unchanged. The clean log contains 29
passing aggregate results and no failure lines.

The per-icon results, icon types, Default Tools, and ToolTypes counts are in
`test-output/icon-format-manifest.json`; the authoritative clean-run output is
`test-output/format-batch-clean.log`. `detectedFormat` remains `UNKNOWN` in
the manifest because this sweep checked DiskObject loadability and metadata,
not the underlying icon image encoding. These disposable-root tests do not
exercise production APPLY/SAVE through the live ENV/ENVARC roots.

## Limitations and next steps

- The original 11-test v0.2.0 run used the saved database before the reset.
  The later v0.2.1 run used the active database and passed all 11 checks.
- The database-level `SYS:Prefs/Env-Archive/deficons.prefs` fallback was not
  exercised because `ENVARC:deficons.prefs` was available.
- The filesystem snapshot does not prove equivalence to the running DefIcons
  provider or Workbench icon cache.
- Full active-vs-persistent reporting is intentionally not performed:
  `LIST ICONS` does not inspect active-only overrides. Use `INFO` for a
  selected type; it may materialise that icon through `ENV:`.
- The association comparison is limited to status, selected source type,
  Workbench icon type, and Default Tool. It does not compare icon bytes,
  ToolTypes, stack size, or image data, so it is not a content-equivalence
  test.
- The historical external-hardlink description does not match the independent
  scratch-path behavior observed on the current boot. Other startup and
  filesystem configurations remain untested; no cache invalidation or
  Workbench refresh guarantee is claimed.
- The generic fallback policy is intentionally explicit but not verified as
  the operating system's universal fallback behavior.
- Parser compatibility remains tested against the archived sample and one
  Amiga database only; the accepted `HUNK_CODE` variation is not confirmed
  against a live database.
- Rules are not retained, interpreted, or evaluated. SETICON/SETTOOL only
  manage default icon DiskObjects; they do not edit recognition rules or
  image pixels. GlowIcon/NewIcons write coverage remains a hardware fixture
  gap.
- The 80-character rule is a conservative AmigaOS 3.2 Advanced Settings
  compatibility policy derived from controlled testing, not an operating
  system version identifier or a proven universal editor limit. Read-only
  commands intentionally remain available for databases rejected from editing.
- Production APPLY/SAVE through the live logical ENV/ENVARC assignments was
  intentionally not attempted. The real-hardware disposable-root harness
  verifies both mutation stages, backups, metadata, source immutability, and
  replacement. The separate scratch-file test verifies ENV/ENVARC
  independence for one namespace, not general aliasing or Workbench refresh.
  Continue to keep production APPLY/SAVE tests on disposable roots.

### Amigent 1.4.0 / WinUAE 6.1.0 Public Beta 22 setup

On 20 November 2026 `amiga_status` identified `WinUAE` at `127.0.0.1` and
reported AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, 68030, 2,080,768
bytes of chip RAM, 268,435,456 bytes of fast RAM, `screen_paused: 0`, and
`poke: 0`. Read-only calls to `amiga_loaded`, `amiga_tasks`, `amiga_exec`,
`amiga_memory`, and `amiga_screens` returned results. The DOS command
`Version LIBS:icon.library` returned 0 and version 47.5; memory reads returned
both disassembly and hex output.

After an initial transport/catalog failure, the follow-up verified detailed
`DefIcons` stack inspection, state capture/comparison, background job output,
screen capture/diff, and emulator status/register reads. Polling a running job
reported its state but no output bytes until completion. The emulator memory
tool returned the same status-JSON structure (with changing frame/cycle values)
for two different addresses, so address-based GDB memory reads remain
untrusted. A whole-machine save returned
a GDB packet error and status showed `stopped (E16)`; explicit resume and final
status both confirmed `running`, and no checkpoint file was created. No
installed icon, recognition rule, startup file, or memory was changed.
Amigent's job runner used its own temporary files under `RAM:`. The physical
A600 was not contacted. The detailed verification matrix and recommended test
workflow are in
[`AMIGENT_1_4_TESTING_PLAN.md`](AMIGENT_1_4_TESTING_PLAN.md).

See [README.md](../README.md) for usage and [CHANGELOG.md](../CHANGELOG.md)
for release history.

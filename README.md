# DefIconsCLI

DefIconsCLI is a standalone AmigaShell utility for inspecting the type
hierarchy in `ENV:deficons.prefs` and the default icons associated with those
types. Version 1.0.0 adds recursive database deletion, subtree movement and
type renaming alongside
offline recognition-definition `REPLACE`, positioned import, safe
`SETICON` and `SETTOOL` management for recognized types, inherited `.info`
cloning, and offline `IMPORT INI` merging. If the active database is unavailable, it tries
`ENVARC:deficons.prefs` and then `SYS:Prefs/Env-Archive/deficons.prefs`.
It does not depend on iTidy2 at build or runtime.

## Documentation

- [User Manual](docs/DefIconsCli_Manual.md): start here for installation,
  supported systems, step-by-step examples, the complete command reference,
  safety and troubleshooting.
- [Command List](docs/CommandList.md): compact syntax and mode reference for
  experienced users and script authors.
- [DefIcons Technical Reference](docs/DefIcons_Technical_Reference.md):
  reverse-engineered database format, recognition, icon and runtime behaviour.
- [Project Status](docs/PROJECT_STATUS.md): build identity, test evidence and
  remaining verification; the latest focused 68000 tests are described in the
  [compatibility corrections report](docs/V1_68000_COMPATIBILITY_CORRECTIONS_REPORT.md).

## Status

Version 1.0.0 implements:

- `CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` for a read-only
  database, persistent icon, inheritance, DiskObject, ToolTypes, and Default
  Tool diagnostic.
- `CHECK ALL [VERBOSE|QUIET]` for a read-only installation health report,
  including independent `ENV:`/`ENVARC:` database validation, byte-identical or
  semantic comparison, associated active/persistent icon differences, and
  documented DefIconsCLI recovery artifacts. `QUIET` keeps findings and the
  compact summary suitable for redirection.
- `TEST <filename> [EXPECT <type>]` for native, active
  DefIcons identification and effective icon metadata inspection.
- `LIST`, `LIST FLAT`, and `LIST VERBOSE` for the DefIcons hierarchy.
- `EXPORT INI` for a deterministic, read-only INI representation of the
  complete database or one portable type definition, with optional
  `DATABASE=<path>` input selection.
- `IMPORT INI` for strict validation and positioned import of one portable
  definition, or explicit `REPLACE` of a complete `Scope=Database` document.
- `IMPORT INI ... REPLACE` for replacing only an existing type's recognition
  record while preserving its spelling, position, hierarchy, and descendants.
- `DELETE TYPE=<name> [RECURSIVE]` for one leaf or an explicitly selected
  complete subtree.
- `MOVE TYPE=<name>` for sibling reordering or reparenting an entire subtree.
- `RENAME TYPE=<name> NEWNAME=<new-name>` for hierarchy-preserving type rename.
- A write-only AmigaOS 3.2 editor compatibility guard that rejects databases or
  imported rules with recognition operands requiring more than 80 escaped
  display characters. The parser and read-only commands retain their existing
  format acceptance.
- Archive-first `LIST ICONS` for persistent icon ownership and resolution.
- `LIST INHERITED` for types without a direct persistent icon.
- `INFO TYPE=<name>` for hierarchy information, icon resolution, icon type,
  Default Tool, logical and physical paths, and active-versus-persistent
  association comparison.
- `CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]` to create a dedicated icon
  from the nearest usable ancestor or the documented generic fallback.
- `SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]`
  to install a complete supplied `.info` icon.
- `SETTOOL TYPE=<name> {TOOL=<path>|CLEAR} [DRYRUN|APPLY|SAVE] [REPLACE]` to
  change or explicitly clear a type's Default Tool, creating a dedicated
  child icon when needed.
- `DELETEICON TYPE=<name> [DRYRUN|APPLY|SAVE]` to remove only the dedicated
  icon and restore normal inheritance.
- `BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE|PERSISTENT|EFFECTIVE]
  [REPLACE]` to copy the resolved complete icon bytes.
- `RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN|APPLY|SAVE] [REPLACE]` to
  restore complete backed-up artwork and metadata byte-for-byte.
- `SETTOOLTYPE TYPE=<name> KEY=<key> {VALUE=<value>|FLAG|ENABLE|DISABLE}
  [DRYRUN|APPLY|SAVE] [REPLACE]` to update one application ToolType.
- `DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN|APPLY|SAVE] [REPLACE]` to
  remove one ToolType without changing artwork or unrelated metadata.
- Bounded parsing and resolution that uses the parsed parent indexes, not a
  hard-coded file-type hierarchy.

`CLONEICON` copies the source `.info` file as opaque bytes and never overwrites
an existing destination. `SETICON` and the metadata commands use icon.library
DiskObjects and staged replacement. SETICON's default policy combines the
target's application ToolTypes and Default Tool with the supplied icon's
artwork and NewIcons graphical ToolTypes. `USESOURCE` retains the supplied
DiskObject metadata instead. These commands do not edit pixels or generate
artwork.
Database-editing commands support create-only `OUTPUT`, preview `DRYRUN`,
active `APPLY`, and persistent-first `SAVE`. Offline operations never overwrite
an existing output or source, and no command claims to reload the running
provider.
`RESTORE FILE=<backup> [DATABASE=<path>] [DRYRUN|APPLY|SAVE]` can validate a
backup without mutation, replace the active database, or restore and synchronise
persistent/active storage. Omitting the mode preserves the legacy installed
restore behaviour. It does not establish that the running DefIcons engine has
reloaded the restored data. No command changes Workbench settings.

`BACKUP` creates a recovery copy only. It refuses all logical destinations
under `ENV:` and `ENVARC:`, direct physical outputs whose parent is the ENV or
ENVARC root, alternative assignments resolving to those roots, and the
installed `SYS:Prefs/Env-Archive/deficons.prefs` file (including physical
parent/name aliases). A file named `DefIcons.prefs` in an unrelated directory
and another filename in the unrelated SYS archive parent remain valid. Store
ordinary recovery copies outside ENV/ENVARC. `RESTORE` deliberately retains its
separate ability to create or replace installed destinations.

### BACKUP/RESTORE status

The project classification is **READY WITH KNOWN LIMITATIONS**.

| Area | Classification |
|---|---|
| BACKUP functionality | Verified |
| RESTORE functionality on disposable databases | Verified |
| Transaction integrity | Verified for tested scenarios |
| Rollback mechanisms | Verified for tested scenarios |
| Native stability with JIT disabled | Verified for tested workload |
| Native stability with JIT enabled | Unresolved intermittent exception |
| Resource leak assessment | Inconclusive |
| Live installed database restoration | Verified on WinUAE and physical A600 |
| DefIcons recognition-rule activation | Verified on WinUAE; corrected physical-A600 retest not performed |

The normal workload is expected to be much smaller than the stress test: one
backup, several definition imports, a few icon or Default Tool changes,
validation, and an occasional restore. The native test completed 600 BACKUP
and RESTORE commands in 42 seconds and is therefore substantially more
intensive than typical interactive use. This context affects investigation
priority but does not excuse or hide the intermittent exception.

See `docs/BACKUP_RESTORE_JIT_COMPARISON_REPORT.md` for the controlled result
and `docs/BACKUP_RESTORE_CRASH_INVESTIGATION.md` for the retained unresolved
evidence.

## Known issues

During extended automated testing under WinUAE with JIT enabled and
fastest-possible CPU emulation, one intermittent illegal-instruction exception
(`80000004`) was observed.

Extensive host regression testing and isolated native component testing did
not reproduce the failure. The identical production executable subsequently
completed 300 consecutive BACKUP and RESTORE cycles with JIT disabled, with no
crashes or binary verification failures.

The underlying cause has not been established. Users experiencing unexpected
instability under WinUAE are advised to try disabling JIT compilation. No JIT
restriction, artificial delay or compiler-setting change has been introduced;
such changes require evidence that they are necessary. The issue remains
documented for future investigation if further evidence becomes available.

## Requirements and build

- Workbench with `workbench.library` version 47 or newer, with a DefIcons
  database available through
  `ENV:`, `ENVARC:`, or `SYS:Prefs/Env-Archive`.
- `TEST` additionally requires `icon.library` V47 and a V47-compatible
  identification hook. DefIcons 47.8 or newer is the minimum documented
  provider version that handles the identification tags.
- VBCC configured for the `aos68k` target and AmigaOS NDK headers/libraries.
- `make`; `gcc` is used for host tests.

DefIconsCLI detects the installed Workbench by opening
`workbench.library` with a zero minimum-version request, reading and closing
the returned library node, and applying a V47 major-version floor. It does not
infer Workbench support from Kickstart or `SysBase`, because those versions do
not necessarily match the installed Workbench. Unsupported or missing
`workbench.library` diagnostics also report the observed Exec and DOS library
versions where available.

Workbench V47 is officially supported. A future installed Workbench major above
47 passes the compatibility floor, but is not thereby claimed as independently
tested or verified. The older `icon.library` v44 floor for `SETICON` and
`SETTOOL` remains a separate requirement.

Database and icon-management commands accept the invocation-local `UNSAFE`
switch where explicitly supported:

```text
DefIconsCLI LIST UNSAFE
DefIconsCLI CHECK DATABASE=RAM:test.prefs UNSAFE
DefIconsCLI EXPORT INI DATABASE=RAM:test.prefs UNSAFE
DefIconsCLI IMPORT INI FILE=RAM:flac.ini OUTPUT=RAM:new.prefs UNSAFE
```

`TEST` does not accept `UNSAFE`: identification itself depends on the V47
`icon.library` API and a supporting provider.

Without `UNSAFE`, an unsupported or missing Workbench library is diagnosed on
stderr and the command returns 10 before loading a database, resolving an icon,
importing INI, or performing another application operation. With `UNSAFE`,
DefIconsCLI emits a prominent stderr warning that the program may crash or
reset the Amiga and then continues. The override exists only for that process
invocation; it never changes preferences or persistent configuration and does
not bypass argument, API-version, database, INI, output, alias, verification,
rollback, DRYRUN, APPLY, SAVE, or REPLACE protections.

Workbench V40 through V46 are not supported. In particular, historical
AmigaOS 3.1 tests reproduced illegal-instruction resets during empty-database
handling and valid recognition-definition import. Explicitly authorised 24 November 2026
`UNSAFE` tests on OS 3.1 also reset during an ordinary 124-type LIST
(`8000 0004`, task `00201620`) and a valid import (`8000 0004`, task
`002F1244`), before controlled return codes or output completion. The startup
guard prevents ordinary use on that installation but does not diagnose or fix
the underlying crash causes.

The Makefile targets 68000 for classic 68k compatibility. From this directory:

The source requests a 64 KB application stack through the VBCC startup
mechanism, with no routine requirement to enlarge the invoking Shell stack.

```text
make
make test
make test-ini
# Historical JSON-reference regression targets remain optional.
make test-json
make test-json-import
make test-amiga-serializer
make test-amiga-ini
make test-amiga-merge
make prepare-68000-test-fixtures
make test-sample SAMPLE=C:\Amiga\Workbench\Prefs\Env-Archive\deficons.prefs
make test-amiga-clone
make clean
```

The AmigaOS 3.2 native regression suite and repeat workflow are documented in
`docs/DEFICONS_68000_MANUAL_TESTS.md`. It is deliberately run from AmigaShell
rather than through Amigent. After a run, validate return codes, INI,
repeated outputs and known binary hashes with:

```text
make analyze-amiga-regression RUN=test-output\amiga-68000\<RUNID>
```

The current production baseline report is
`AMIGAOS32_REGRESSION_REPORT.md`.

The Amiga executable is written to `build/DefIconsCLI`. Host tests cover the
parser, resolver, clone planning/copy outcomes, the byte-identical DefIcons
serializer round trip, strict INI import, all 124 archived recognition-record
round trips, merge semantics, and import command
arguments, plus the Workbench version matrix, missing-library handling, UNSAFE
policy, stream separation and retained API guards. The production executable
includes the same serializer, INI importer, merge engine and INI exporter used
by the host utilities:

```text
build\deficons_export_ini.exe tests\DefIconsSetting test-output\deficons.ini
build\deficons_export_ini.exe tests\DefIconsSetting test-output\mp3.ini TYPE=mp3
```

Existing host output requires an explicit `--overwrite` option. `make test-ini`
validates all 124 sample types, representative targeted types, recognition
operands, hierarchy, determinism, serializer equivalence, and strict malformed
input rejection. The exporter is part of the production Amiga executable.
See `docs/DEFICONS_INI_SPECIFICATION.md`.

The separate host validator accepts the portable schema and never writes a
preferences database:

```text
build\deficons_validate_ini.exe tests\fixtures\flac.ini
build\deficons_validate_ini.exe --show-hex tests\fixtures\flac.ini
```

`make test-ini` checks exact record reconstruction for all 124 archived
types, merge and replacement behavior, numeric boundaries, CRLF input, and
strict malformed-input rejection.

The production import command validates an existing database and imported
definition, then inserts or replaces the type at the selected position:

```text
DefIconsCLI IMPORT INI FILE=TYPE.ini DATABASE=INPUT_DATABASE OUTPUT=OUTPUT_DATABASE
DefIconsCLI IMPORT INI FILE=TYPE.ini DATABASE=INPUT_DATABASE BEFORE=wav OUTPUT=OUTPUT_DATABASE
DefIconsCLI IMPORT INI FILE=TYPE.ini DATABASE=INPUT_DATABASE AFTER=wav OUTPUT=OUTPUT_DATABASE
DefIconsCLI IMPORT INI FILE=TYPE.ini DATABASE=INPUT_DATABASE REPLACE OUTPUT=OUTPUT_DATABASE
DefIconsCLI IMPORT INI FILE=TYPE.ini DRYRUN
DefIconsCLI IMPORT INI FILE=TYPE.ini APPLY
DefIconsCLI IMPORT INI FILE=TYPE.ini REPLACE SAVE
```

Without `OUTPUT` the operation mode defaults to `DRYRUN`. Offline `OUTPUT`
keeps create-only protection. `APPLY` transactionally replaces only
`ENV:DefIcons.prefs`; `SAVE` transactionally updates
`ENVARC:DefIcons.prefs` and synchronises `ENV:DefIcons.prefs`.
All generated databases are serialized, parsed and validated before writes.
`DATABASE` remains valid with `OUTPUT` and `DRYRUN`, but not with `APPLY` or
`SAVE`. `make test-ini` proves that the
archived 124-type database becomes a valid 125-type database while all
existing records, relationships, and recognition rules remain unchanged.
The portable merge module is used by the host tests and production `IMPORT
INI`; see `docs/DEFICONS_MERGE_DESIGN.md`.
`make clean` removes generated objects and test binaries but preserves the
Amiga smoke-test script.

## Commands

```text
DefIconsCLI EXPORT INI
DefIconsCLI EXPORT INI TYPE=<name>
DefIconsCLI EXPORT INI DATABASE=<path>
DefIconsCLI EXPORT INI TYPE=<name> DATABASE=<path>
DefIconsCLI IMPORT INI FILE=<ini-file> OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> DATABASE=<source-prefs-file> OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> FIRST OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> LAST OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> BEFORE=<type> OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> AFTER=<type> OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> REPLACE OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> REPLACE DATABASE=<source-prefs-file> OUTPUT=<prefs-file>
DefIconsCLI IMPORT INI FILE=<ini-file> [REPLACE] [position] [DRYRUN|APPLY|SAVE]
DefIconsCLI DELETE TYPE=<name> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> DATABASE=<source-prefs-file> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> [DRYRUN|APPLY|SAVE]
DefIconsCLI DELETE TYPE=<name> RECURSIVE [DRYRUN|APPLY|SAVE]
DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>] [FIRST|LAST|BEFORE=<type>|AFTER=<type>] [DRYRUN|APPLY|SAVE]
DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DRYRUN|APPLY|SAVE]
DefIconsCLI LIST
DefIconsCLI LIST FLAT
DefIconsCLI LIST VERBOSE
DefIconsCLI LIST ICONS
DefIconsCLI LIST INHERITED
DefIconsCLI LIST DATABASE=<path>
DefIconsCLI LIST FLAT DATABASE=<path>
DefIconsCLI LIST VERBOSE DATABASE=<path>
DefIconsCLI LIST ICONS DATABASE=<path>
DefIconsCLI LIST INHERITED DATABASE=<path>
DefIconsCLI CHECK
DefIconsCLI CHECK VERBOSE
DefIconsCLI CHECK TYPE=<name>
DefIconsCLI CHECK VERBOSE TYPE=<name> DATABASE=<path>
DefIconsCLI INFO TYPE=<name>
DefIconsCLI INFO TYPE=<name> DATABASE=<path>
DefIconsCLI TEST <filename>
DefIconsCLI TEST <filename> EXPECT <type>
DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]
DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>|CLEAR} [DRYRUN|APPLY|SAVE] [REPLACE]
DefIconsCLI BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE|PERSISTENT|EFFECTIVE] [REPLACE]
DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN|APPLY|SAVE] [REPLACE]
```

`BACKUPICON` defaults to EFFECTIVE resolution, reports the actual dedicated or
inherited source, and preserves the complete `.info` bytes. `RESTOREICON`
restores the backup itself rather than merging metadata: APPLY replaces the
active icon and SAVE synchronises persistent and active copies. This differs
from `SETICON`, whose default policy preserves the target's application
metadata.

`TEST` accepts absolute and relative AmigaDOS paths. Quote paths containing
spaces. It queries the currently installed global identification hook on each
invocation; it does not evaluate the parsed recognition rules, infer a type
from an extension, start an ARexx process, refresh Workbench, or apply unsaved
rules. `DATABASE` is rejected because native classification always comes from
the running DefIcons engine. Hierarchy information is read only from
`ENV:DefIcons.prefs`; TEST never falls back to `ENVARC:DefIcons.prefs` for that
snapshot. If the active preferences cannot be accessed or parsed, native
identification and available icon metadata continue, with hierarchy marked
unavailable.

`IMPORT INI` validates one recognition definition, reads and validates a source
database, resolves its parent, and inserts the type at the selected direct-child
position. FIRST and LAST select the parent's first or final child. BEFORE and
AFTER require an unambiguous existing immediate sibling under that same parent;
AFTER a sibling places the new type after the sibling's complete descendant
subtree. Omitted positioning is LAST. Without `DATABASE`, source selection is the same
ENV/ENVARC/SYS search used by `EXPORT INI`. The selected source is reported
on standard error; normal INI export output remains uncontaminated.

A `Scope=Database` input reconstructs all types as one complete database.
It requires `REPLACE` and rejects FIRST/LAST/BEFORE/AFTER because the document
provides total hierarchy and sibling ordering. All definitions are validated
before OUTPUT, DRYRUN, APPLY or SAVE starts its transaction; a malformed
complete document cannot become a partial merge.

With `REPLACE`, the imported name must resolve uniquely to an existing
definition. The existing database remains authoritative for its exact spelling,
parent, generation, order and descendants. Root definitions use `parent:
null`. REPLACE is not an upsert: a missing target is rejected, parent mismatches
cannot move a type, and positioning switches cannot be combined with it. Only
the validated recognition action stream is substituted. Parent definitions can
be replaced without deleting their descendants. An identical replacement
preserves the known lossless fixture byte-for-byte but still creates the
requested new output file.

`DELETE` uses the same source-selection policy when `DATABASE` is omitted.
It accepts only an existing leaf type unless `RECURSIVE` is explicitly
specified. Recursive deletion removes all descendants in one mutation.
Unknown or ambiguous names and a deletion that would leave an empty database
are rejected. It preserves all remaining raw recognition records, parent
relationships, and relative ordering, then validates the serialized database
before writing. It removes no default icon, Default Tool, ToolType, artwork,
or other icon metadata, and does not require `icon.library`.

`MOVE` moves a type and all descendants together. Positioning follows IMPORT
semantics; PARENT alone defaults to LAST. Cycles, self/descendant parents, and
non-sibling BEFORE/AFTER targets are rejected. `RENAME` preserves all bytes
after the old name, its parent, ordering and descendants. Exact-name no-ops and
position no-ops do not rewrite the database. Neither command changes default
icon files, but inheritance and dedicated-icon association may consequently
change.

SAVE checks the persistent database independently after an active MOVE or
RENAME no-op. If APPLY already changed ENV but ENVARC still differs, a later
SAVE synchronizes it; if both already match, SAVE avoids the transaction.
Repeating a completed deletion or referring to a renamed type by its old name
is an error because the active source has already changed.

Existing top-level entries can be reordered, but nested entries are not
promoted to a new root. The native database parser can decode multiple
generation-1 records, but the official DefIcons Preferences editor loses the
original root view in that arrangement and cannot save/reopen it reliably.
MOVE ROOT is therefore intentionally unsupported in this phase.

The merge preserves every existing record, regenerates hierarchy transitions,
serializes and reparses the complete output, then creates the requested file
through a private temporary directory in the destination drawer. The
destination must not already exist. Paths into `ENV:`, `ENVARC:`, their
assigned physical roots, and known installed `deficons.prefs` locations are
rejected. Input/output aliases are also rejected. Temporary data is removed
on failure. The final same-volume `Rename` is relied on to refuse a concurrent
existing destination; filesystem-wide atomicity is not promised.

Before ordinary insertion, `IMPORT INI` scans the selected
source database and imported recognition record for an operand whose displayed
representation requires more than 80 characters. Printable bytes count as one,
quotes and backslashes as two, and control/non-ASCII bytes as four (`\xHH`).
Either input is rejected with the type, opcode, byte offset, and measured
escaped length. Every incompatible operand is reported before rejection.
There is no override because the limit protects against a
reproduced AmigaOS 3.2 DefaultIcons Advanced Settings crash pattern rather
than expressing a binary-format limit.

This check does not change parsing, `LIST`, `INFO`, or `EXPORT INI`; unusual
rules remain readable and exportable when structurally valid. The separate
80-character policy is twice the 40-character maximum observed in the native
OS3.2 fixture and is intentionally separate from raw operand-length limits.

Offline `OUTPUT` operations reject existing outputs, source
aliases, protected `ENV:`/`ENVARC:` destinations, and known installed
preferences paths. They stage and verify bytes before and after the final
rename. These commands do not change installed preferences, activate a
database, or claim filesystem-wide atomicity. Deleting and reimporting a
type may change its sibling position because `IMPORT INI` inserts it as the
last child; recognition precedence is therefore not guaranteed to remain
unchanged unless the original position is restored with FIRST, LAST, BEFORE,
or AFTER.

BACKUP uses the same protected-output classifier. Direct `ENV:` and `ENVARC:`
outputs are rejected even when their assignment or file is absent. For
physical and assignment aliases, the destination parent is compared with the
protected parents by DOS object identity; only an exact `SameLock(LOCK_SAME)`
match is protected. A genuinely missing protected root does not block an
unrelated backup, while an unexpected inspection error refuses the operation
because the necessary identity decision could not be established.

`OUTPUT`, `DRYRUN`, `APPLY`, and `SAVE` are mutually exclusive. Direct modes
use the active installed database as their source; an explicit `DATABASE`
is rejected with `APPLY` or `SAVE`. `SAVE` reports whether the active and
persistent databases differed before the command because that operation can
persist existing session-only changes. The following remain offline forms:

```text
DefIconsCLI IMPORT INI FILE=RAM:flac.ini OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:DefIconsSetting OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:DefIconsSetting BEFORE=wav OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT INI FILE=RAM:flac-corrected.ini REPLACE DATABASE=RAM:with-flac.prefs OUTPUT=RAM:corrected-deficons.prefs
```

`DRYRUN` validates and reports the complete proposed database without
writing either installed destination. Direct writes reuse the RESTORE
transaction machinery: stage and verify each replacement, preserve the
original, commit and verify, roll back failures, and retain recovery files
when rollback cannot recover the original state. The active ENV destination
uses a verified shadow write to avoid AmigaOS 3.2 lazy-handler DOS 203 Rename
collisions; persistent ENVARC writes retain staged Rename. A cleanup failure
after a verified commit is reported with warning return code 5. Neither file verification
nor a successful transaction establishes that a running DefIcons provider
has loaded the new recognition rules. DefIconsCLI has no verified reload
interface; DefIcons may require restarting or the Amiga may require rebooting.

On 19 November 2026, the 68000 production executable merged the checked FLAC
fixture into `tests\DefIconsSetting` on real Amiga hardware. Both the explicit
database and normal default selection produced 2,776 bytes with SHA-256
`18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
The original 2,752-byte database and the exchange fixtures remained unchanged.

`EXPORT INI` writes to standard output with no banner or status text. Without
`TYPE`, it emits the complete ordered `Scope=Database` export. With `TYPE`, it
emits one portable `Scope=Type` definition containing the exact name, parent
name, and complete ordered recognition action sequence. The latter excludes
source offsets, indexes, hierarchy transition bytes, icon associations, and
database metadata. The final `END` action is explicit. Every variable binary
operand is represented by readable signed length plus lossless hexadecimal
bytes.

Type lookup is ASCII case-insensitive; case-only collisions fail as ambiguous.
Parents and children are references or context, not recursively exported.
A macroclass exports only its own rules. Unknown types are reported on stderr
before any INI is written.

The normal input selection is `ENV:deficons.prefs`, then
`ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`. An explicit `DATABASE` performs one
read-only lookup without fallback.

```text
DefIconsCLI EXPORT INI >RAM:DefIcons.ini
DefIconsCLI EXPORT INI TYPE=mp3 >RAM:mp3.ini
DefIconsCLI EXPORT INI DATABASE=RAM:DefIconsSetting >RAM:DefIcons.ini
DefIconsCLI EXPORT INI TYPE=mp3 DATABASE=RAM:DefIconsSetting >RAM:mp3.ini
```

On the tested AmigaOS 3.2 Shell, ordinary `>` redirects both command output and
diagnostics. Use `>RAM:mp3.ini *>RAM:errors.txt` when a failed export must leave
its data stream empty and send diagnostics to a separate file. `2>` is not
equivalent on that Shell.

`LIST` prints the indented hierarchy; `FLAT` prints one type name per line;
`VERBOSE` includes parent, one-based generation, and child status. These three
commands retain their 0.1.0 output behavior and do not require `icon.library`.
All three accept `DATABASE=<path>`; `LIST FLAT` remains one type name per line
with no banner or selected-database text, preserving its machine-readable
contract.

`LIST ICONS` resolves only the PERSISTENT scope (`ENVARC:Sys`). It reports
the selected source type, logical AmigaDOS path, physical path when
reliably known, Workbench icon type, and Default Tool. It prints
`ACTIVE=NOT INSPECTED` rather than opening every icon through `ENV:`; this
avoids needlessly materialising archived icons on demand. An active-only
override therefore requires an explicit `INFO TYPE=<name>` inspection.

`LIST INHERITED` lists types without a verified direct persistent icon.
Their result may be an ancestor icon (`INHERITED`), the CLI's generic
fallback (`FALLBACK`), `MISSING`, or `ERROR`. An inaccessible/unreadable
direct icon is reported as `ERROR`, not silently omitted. `MISSING` means no
persistent direct, ancestor, or generic-fallback icon was resolved; it does
not mean an icon is unavailable through the active environment.

`INFO TYPE=<name>` reports the type's parent, generation, child status, and
both icon scopes. It accepts `DATABASE=<path>`; type lookup and ancestor
selection then use the offline database while icon probing continues against
the established persistent and active icon collections. This explicitly
requested active inspection opens only the
selected type and any needed ancestors/fallbacks through `ENV:`. On systems
using an external hardlink from `ENV:` to `ENVARC:`, such access may
materialise an archived file in the active RAM environment. The output
distinguishes the logical path from the physical path and physical scope.

The active/persistent association comparison checks resolution status,
selected source type, Workbench icon type, Default Tool, ToolType count and
ToolType entries. It deliberately ignores logical/physical path and storage
scope. It does not compare complete file bytes, stack size, image data, or
other opaque icon contents. Missing,
uninspectable, or fallback-backed results are `NOT COMPARABLE`, not evidence
that two icons are identical or that the active scope was available.

Except for TEST, the ACTIVE database is preferred. If it is unavailable, the
selected saved snapshot is printed and a diagnostic is sent to standard error.
TEST uses only `ENV:DefIcons.prefs` and does not select an ENVARC or SYS saved
snapshot. Icon lookup similarly falls back to `SYS:Prefs/Env-Archive/Sys/`
when the requested scope root is unavailable. Any result supplied by that
saved directory is explicitly marked `PERSISTENT FALLBACK`; it is not
evidence of the live Workbench icon.

### DATABASE command matrix

| Command | `DATABASE=<path>` | Without `DATABASE` |
| --- | --- | --- |
| `LIST` | Supported | ENV, ENVARC, then SYS archive |
| `LIST FLAT` | Supported; output remains names only | Same fallback |
| `LIST VERBOSE` | Supported | Same fallback |
| `LIST ICONS` | Supported; icons remain persistent-inventory based | Same fallback |
| `LIST INHERITED` | Supported; hierarchy comes from the selected database | Same fallback |
| `INFO TYPE=<name>` | Supported; both active and persistent icon scopes remain available | Same fallback |
| `CHECK` | Supported | Same fallback |
| `TEST` | Rejected with return code 10 | Active `ENV:DefIcons.prefs` only; native identification continues if hierarchy is unavailable |
| `EXPORT INI` | Supported | Same fallback |
| `IMPORT INI` / `DELETE` | Supported as the offline source database | Same fallback; output is separate |
| `CLONEICON`, `SETICON`, `SETTOOL` | Not supported in this version | Installed database selection only |

All explicit read-only `DATABASE` selections use one bounded file read and the
production parser. A missing, unreadable, or malformed explicit database is
fatal; the installed database is never used as a silent fallback.

`CLONEICON`, `SETICON`, and `SETTOOL` intentionally remain outside this
extension. An offline recognition type can differ from the installed
configuration, but these commands can create or replace installed icons.
Adding `DATABASE` to them requires a separately designed confirmation and
safety policy for whether a user intends to validate-only, mutate active
icons, persist archive icons, or target only a disposable installation.

Type names are matched using ASCII case-insensitive comparison, consistent
with the command names. If a database contains names that collide under that
comparison, lookup fails as ambiguous rather than selecting one.

### CLONEICON safety and modes

```text
DefIconsCLI CLONEICON TYPE=<name> DRYRUN
DefIconsCLI CLONEICON TYPE=<name> APPLY
DefIconsCLI CLONEICON TYPE=<name> SAVE
```

With no mode, `DRYRUN` is used. It previews the `SAVE` plan: both the active
`ENV:Sys/def_<type>.info` and persistent
`ENVARC:Sys/def_<type>.info` destinations are checked, and no icon file is
written. Explicit `APPLY` writes only to `ENV:Sys`; it is intended for the
current session and may not survive restart. Explicit `SAVE` creates and
verifies the persistent icon first, then creates and verifies the active copy.
An incomplete second stage is reported as partial success and returns an
error code. `APPLY` and `SAVE` cannot be combined.

The requested name must be a parsed DefIcons type. The command refuses if
that type already has a direct icon in either scope. For an inherited type,
it selects the nearest usable ancestor from the parsed hierarchy; if none
exists, it uses the CLI's existing generic fallback policy (`def_project.info`,
then `def_tool.info`). The new file is always named
`def_<requested-type>.info`, never after the ancestor. The selected source is
read and validated with `icon.library`, then copied directly as a binary file.
Default Tool, ToolTypes, both icon images, GlowIcon/ColorIcon or NewIcons
payloads, stack size, icon type, and all other file contents are preserved
byte-for-byte.

Filesystem metadata such as protection bits, comments, and timestamps is not
preserved; the destination receives the filesystem's normal creation
attributes. A bounded binary copy is staged in a uniquely created temporary
directory beside each destination, compared byte-for-byte with the source,
renamed to the final name, and verified again. Classic AmigaDOS does not
provide an exclusive-create flag for `Open(MODE_NEWFILE)`, so the temporary
directory reserves a private namespace first. The final same-volume `Rename`
is relied on to refuse an existing destination; this was confirmed on the
emulator and on the tested real Amiga RAM filesystem. A concurrent external
writer cannot be made fully transactional on all filesystems. If a path is
inaccessible, an existing
destination is found (including active-only icons), or `ENV:` and `ENVARC:`
have the same DOS object identity, the command refuses to write. Identity is
checked with both file locks (when files exist) and parent locks plus the
case-insensitive final name (including absent files). APPLY additionally
checks the physical `SYS:Prefs/Env-Archive/Sys` fallback location. Required
identity that cannot be established is treated conservatively as an error.

Database reads, icon-root resolution and clone-backend DOS access failures
report operation, path, numeric error and fallback attempts where available.
Normal missing icon candidates are not reported as errors.

Type names containing AmigaDOS path separators (`/`, `\`, or `:`) or pattern
characters (`*`, `?`, or `#`) are refused for cloning so a database name
cannot redirect a destination outside the default icon directory.

On AmigaOS 3.2-style external-hardlink setups, checking a candidate through
`ENV:` may materialise that one archived icon in RAM. The command does not
change assigns or bulk-copy the archive. `LIST ICONS` remains archive-first
and does not probe `ENV:`. Existing links involving `def_RAM.info` are
protected by the same destination and alias checks; no overwrite mode is
provided.

### SETICON and SETTOOL

```text
DefIconsCLI SETICON TYPE=zip ICON="Work:Icons/ZIP.info" DRYRUN
DefIconsCLI SETICON TYPE=zip ICON="Work:Icons/ZIP.info" APPLY
DefIconsCLI SETICON TYPE=zip ICON="Work:Icons/ZIP.info" SAVE REPLACE
DefIconsCLI SETICON TYPE=zip ICON="Work:Icons/ZIP.info" SAVE USESOURCE
DefIconsCLI SETTOOL TYPE=mod TOOL="Work:Eagle Player/Player" DRYRUN
DefIconsCLI SETTOOL TYPE=mod TOOL="Work:Eagle Player/Player" SAVE
DefIconsCLI SETTOOL TYPE=archive CLEAR APPLY
DefIconsCLI SETTOOL TYPE=archive CLEAR SAVE REPLACE
```

Omitting the mode means `DRYRUN`. DRYRUN does not call the mutation writer,
but resolving an effective icon through an on-demand `ENV:` handler may
materialize that icon in the active RAM cache. `APPLY` writes only to the active
`ENV:Sys/def_<type>.info`; `SAVE` writes and verifies `ENVARC:Sys` first,
then rechecks and, when necessary, activates the icon in `ENV:Sys`, preserving
each scope's Default Tool independently when `PRESERVETOOL` is selected. If
the complete intended active DiskObject semantics are already visible after
the persistent save, the redundant active replacement is not performed. Both roots are checked
before writes. Existing-file identity aliases, same-parent/name aliases for
absent targets, and active aliases of the physical SYS archive are refused.
Indeterminate required identity also refuses the operation. A partial SAVE is
reported as an error with the two stage results shown separately.

If either target already exists, both commands refuse unless `REPLACE` is
explicit. Before replacement, the old `.info` is copied into a uniquely
created sibling backup directory as `original.info`; the backup is byte-
verified and retained after success. The new icon is staged through
icon.library and compared for complete supported semantics. Persistent
destinations use same-volume rename; active destinations use a verified
icon.library shadow write so an AmigaOS 3.2 external hardlink cannot make the
archive reappear in a supposedly vacant rename slot. If installation or
verification fails, the old destination is restored and verified when safe.
A commit whose non-essential cleanup fails is reported as a warning, with
the held-original/recovery paths retained. Keep the reported backup until the new icon has been
checked; recovery should first preserve any current target, then restore the
backup to the corresponding ENV or ENVARC destination.

`SETICON` accepts an existing `.info` file and never changes the user's
source. The default `PRESERVETOOL` policy keeps a dedicated target's current
Default Tool independently in each destination; when the type inherits, it
keeps that scope's effective inherited Default Tool. `USESOURCE` instead uses the supplied
icon's Default Tool and ToolTypes. Both policies use the complete source
DiskObject and its artwork. The file is serialized by icon.library, so
byte-for-byte identity is not promised and filesystem comments, protection
bits, and timestamps are not preserved. No icon pixels are decoded for
editing or modified deliberately.

`SETTOOL` changes only `do_DefaultTool` on the effective existing DiskObject.
`CLEAR` is an explicit override to `NULL`; `TOOL=""` and the combination
`TOOL=... CLEAR` are rejected. CLEAR never modifies an inherited parent:
for inherited types it writes a dedicated `def_<type>.info`, never its
ancestor. Artwork, selected artwork, ToolTypes, icon type, stack size, and
other DiskObject metadata are preserved by the icon.library round-trip and
were compared in the disposable hardware harness. Production staged and final
verification reload both DiskObjects and compare the supported semantic
fields, including Default Tool, ToolTypes, type, stack, position and image
data; a matching Default Tool alone is never sufficient. AmigaDOS paths with
spaces and assigns are accepted. A missing executable is a warning, not a
failure, and DefIconsCLI never launches the selected program.

These commands require `icon.library` version 44 or newer for
`PutIconTagList`. On older libraries they fail cleanly with return code 10.
The tested 68040 AmigaOS 3.2 system has icon.library 47.5.

## ENV: and ENVARC: behavior

The external-hardlink layout described below is specific to the earlier
startup configuration documented in
`docs/DefIconsCli_ENV_ENVARC_Design_Notes.md`; it is not assumed for every
Amiga. On the real 68040 target tested for v0.4.0, `ENV:` mapped to
`RAM Disk:ENV` and `ENVARC:` to `Workbench:Prefs/Env-Archive`. An explicit
`INFO` request had previously resolved an accessed active icon under
`RAM Disk:ENV/sys`. A later uniquely named scratch-path test found that
active and archived files are independent on this boot: an archive-only
marker was not visible through ENV, active writes did not appear in ENVARC,
and changing the archived marker did not change an existing active marker.
Both writes are therefore required for reliable SAVE on this machine. See
`docs/PROJECT_STATUS.md` for the detailed observations and cleanup record.

On the AmigaOS 3.2-style startup configuration documented in
`docs/DefIconsCli_ENV_ENVARC_Design_Notes.md`, `RAM:ENV` can be an external
hardlink to `ENVARC:` and `ENV:` is assigned to `RAM:ENV`. Archived files
are then available through the active environment on demand instead of
being bulk-copied at boot. This external hardlink is distinct from the
separate soft link used for `RAM:Disk.info`. Older eager-copy setups remain
supported; DefIconsCLI does not change either assignment or copy icons.

Example shape (values depend on the machine's database and icon files):

```text
DefIconsCLI 0.2.1

Database: ENV:deficons.prefs
Resolution: filesystem-derived; not the live Workbench cache
Inventory: PERSISTENT=ENVARC:Sys; ENV: is not probed
Active metadata can be inspected with INFO TYPE=<name>.

lharc | PERSISTENT data=PERSISTENT OWN source=lharc
       logical=ENVARC:Sys/def_lharc.info
       physical=Workbench:Prefs/Env-Archive/Sys/def_lharc.info
       tool=SYS:Programs/Voodoo-X/Voodoo-X | ACTIVE=NOT INSPECTED
```

## Resolution and status meanings

### Native identification

`TEST` first calls V47 `GetIconTagList()` with a 256-byte
`ICONGETA_IdentifyBuffer` and `ICONGETA_IdentifyOnly=TRUE`. This returns the
raw provider type without loading an icon; an empty buffer is an
identification failure, not a successful generic `project` result.
DefIconsCLI separately verifies that the object is a file and that the global
identification hook exists.

A second `GetIconTagList()` retrieves the file-associated DiskObject with
`ICONGETA_FailIfUnavailable=FALSE`. That call returns a real DiskObject for a
file with an existing `.info` file, or a generated/default DiskObject when the
global hook supplies one. `ICONGETA_IsDefaultIcon` reports that distinction.
Palette remapping and mask generation are disabled for this CLI-only
inspection. Every returned DiskObject is released with `FreeDiskObject()`.

For a file that already has a real icon, the original filename call cannot
also return its hypothetical default icon. DefIconsCLI therefore resolves the
recognized type through its hierarchy and makes a separate named-default
request with `ICONGETA_GetDefaultName`. The result is labeled as native
default-template metadata. Active/persistent `ENV:Sys` and `ENVARC:Sys`
paths remain filesystem-derived candidates; they are not claimed as the
runtime source unless the native API itself returned that evidence.

Example:

```text
File:              Workbench:Temp/amigent.lha
Identification:    OK
Identified type:   lharc
Parent type:       archive
Root category:     project
Real .info file:   NO

Expected type:   lharc
Identified type: lharc
Result:          PASS
```

If `DATABASE` is supplied with TEST, DefIconsCLI returns 10 before reading
the alternative path, identifying the file, or resolving icons.

The report includes the file-associated icon kind, Workbench DiskObject type,
Default Tool, all bounded ToolTypes including empty entries, stack size, and
classic icon dimensions where present. Missing Default Tools and empty
ToolType arrays are reported directly from the DiskObject. No Default Tool is
executed and no `.info` or preferences file is changed. Recognition and
metadata come from the active provider; the parsed database only supplies
parent/root and active/persistent template-inheritance context. If that
snapshot is unavailable or malformed, native identification still runs and
the hierarchy is marked omitted.

Each requested scope is resolved independently. The resolver checks the
requested type, then walks its parsed parents to the nearest usable icon.
The ACTIVE scope uses `ENV:Sys`; the PERSISTENT scope uses `ENVARC:Sys`.
Persistent inventory and `LIST INHERITED` do not probe `ENV:`. `INFO` uses
`NameFromLock` to report the actual physical path reached by DOS assigns;
an active logical path can therefore be backed by a persistent physical
file. If a requested scope root is unavailable, the resolver may use
`SYS:Prefs/Env-Archive/Sys/`, and marks that fallback.

If no type or ancestor has an icon, DefIconsCLI tries `def_project.info`, then
`def_tool.info`, in the same scope as a clearly labeled generic fallback.
This fallback is a filesystem-derived CLI policy informed by the existing
iTidy2 resolver; it is not a claim that Workbench uses that icon for the type.
If neither file exists, the result is `MISSING`.

| Status | Meaning |
| --- | --- |
| `OWN` | The requested type has a usable direct icon in this scope. |
| `INHERITED` | The nearest ancestor with a usable icon supplies the result. |
| `FALLBACK` | No type or ancestor icon was found; the CLI generic fallback was used. |
| `MISSING` | No direct, ancestor, or generic fallback icon was found in the requested inventory. |
| `ERROR` | Access, provenance, or icon.library inspection failed; no reliable result is claimed. |

An icon file that opens but cannot be loaded by `GetDiskObject()` is `ERROR`,
not `MISSING`. A Default Tool that is absent or empty is printed as
`(not set)`. Results are filesystem-derived; they do not prove which icon is
currently cached or drawn by Workbench. A traditional eager-copy `ENV:`
configuration remains supported, but archive-first commands still avoid
walking the active copy unnecessarily.

## Return codes

- `0` (`RETURN_OK`): command completed without errors or warnings. For
  commands other than CHECK, a missing icon is a valid result.
- `5` (`RETURN_WARN`): CHECK found warnings or unverified conditions, a
  committed icon update retained a non-critical cleanup error, or a
  read-only command parsed a valid empty database.
- `10` (`RETURN_ERROR`): invalid arguments, unknown/ambiguous type, file
  access or format error, a CHECK error, unreliable icon inspection, or
  output error. It is also used when the installed Workbench is below V47
  (or `workbench.library` cannot be opened) and `UNSAFE` was not supplied.
- `20` (`RETURN_FAIL`): insufficient memory.

For `TEST`, `0` means identification succeeded (including a matching EXPECT),
`5` means the expected type did not match or successful identification could
not be accompanied by an associated/default icon, `10` means a missing file,
non-file object, identification failure, invalid arguments, or output error,
and `20` means insufficient memory or unsupported V47 icon/provider support.
Thus a successful `project` classification is distinct from unavailable
identification, while icon unavailability is non-fatal to the classification.

For `CLONEICON`, `0` means DRYRUN preflight, APPLY, or SAVE completed;
`10` means an existing destination, invalid/missing source, path/I/O error,
or partial SAVE; `20` means insufficient memory. A partial SAVE is never
reported as success.

For `SETICON` and `SETTOOL`, return code 0 means the plan or requested
operation completed. Return code 5 means the intended icon was committed and
verified but required cleanup did not complete. Existing destinations without `REPLACE`, invalid or
missing sources, failed backups, write/verification errors, rollback errors,
and partial SAVE return 10. Insufficient memory returns 20. A missing
SETTOOL executable is reported as a warning and does not prevent success.

`EXPORT INI` returns 0 after a complete flush, 5 for a valid empty database,
10 for invalid arguments, input/parse/output errors, and 20 for insufficient
memory.

`CHECK` validates the persistent `ENVARC:Sys` inventory and its documented
`SYS:Prefs/Env-Archive/Sys` fallback. `CHECK ALL` additionally opens
`ENV:DefIcons.prefs` and `ENVARC:DefIcons.prefs` independently. It reports each
scope's availability, readability, structural validity and type count, then
classifies the pair as byte-identical, semantically equivalent, semantically
divergent, or not comparable. Harmless trailing hunk padding is ignored by the
semantic comparison; valid divergence is informational. If one scope is
unavailable or invalid, the other valid scope can still drive associated-icon
diagnostics.

CHECK concerns only the DefIcons configuration and icons associated with
recognized types. It never scans for orphaned or unassociated `def_*.info`
files, because AmigaOS, Workbench and third-party software can own defaults
independently. Orphan detection, automatic repair, recovery cleanup and
classification of unrelated Workbench defaults are deliberately outside
version 1.0. The read-only recovery section is limited to documented `DBK`
database and `DIC` icon transaction artifacts in ENV/ENVARC configuration
roots; uncertain ownership or state is stated explicitly.

CHECK never writes, repairs, deletes, launches, or refreshes anything. A
successful inherited or generic-fallback icon is not a warning. Direct and
effective inherited icons are decoded once through the resolver cache, and
Default Tool paths shared by multiple types are checked once. Absolute and
assign-based paths are opened read-only; bare command names and inaccessible
locations are reported as unverified rather than incorrectly missing.
Existence does not prove that a Default Tool is executable or will launch.

DiskObject inspection is limited to values exposed safely by `icon.library`:
recognized Workbench icon type, Default Tool, and bounded ToolTypes traversal.
It deliberately does not perform pixel artwork validation or interpret custom
ToolTypes as paths. CHECK reports case-insensitive duplicate application keys
and reliably detectable malformed entries, while excluding NewIcons graphical
keys and separator/header entries. INFO lists application ToolTypes and their
disabled notation, but omits graphical payload strings. Filesystem reads can materialize environment-backed data according to the
operating-system assignment in use. CHECK does not deliberately enumerate
physical cache residency, because that can itself influence a lazy `ENV:`.
The result remains a logical configuration report rather than a live
Workbench cache inventory. CHECK does not change assignments or write
installed preferences/icons.

Diagnostics go to standard error; normal output goes to standard output.

## Tests and Amiga integration

The development-only [recognition fixture collection](tests/fixtures/README.md)
covers playable MODs, IFF media, JPEG, text, an AmigaDOS script, a 68000 Hunk,
an archive, an opaque binary and an empty file. Run `make test-recognition-fixtures`
for host validation. The WinUAE runner pins the recognition database and
compares native identification and default icon diagnostics.

Run the host tests with `make test`. They use synthetic hierarchy and icon
fixtures and cover direct, inherited, nearest-ancestor, fallback, missing,
error, case-insensitive lookup, cache, parent-cycle behavior, archive-first
listing, distinct logical/physical paths, metadata comparison semantics,
clone dry-run, APPLY/SAVE byte preservation, existing destinations, aliases,
path-construction and copy allocation failures, and partial SAVE reporting.
The mutation suite also covers inherited planning, PRESERVETOOL/USESOURCE,
mandatory REPLACE, alias refusal, paths with spaces, missing-tool warnings,
and partial SAVE.
The host clone fixture includes Default Tool and ToolTypes markers. The
`make test-amiga-clone` target builds a 68000 harness that runs the clone
planner and DOS backend against disposable roots under
`RAM:DefIconsCLI-v040-20261118/CloneRoots/`; it refuses to reuse that directory and
removes only the files and directories it creates.

`make test-icon-format-manifest` inspects the retained 29 `.info` fixtures by
content, validates their recorded sizes and SHA-256 hashes, and updates
`test-output/icon-format-manifest.json`. It distinguishes classic planar
DiskObject images, NewIcons IM1/IM2 ToolTypes, and AmigaOS GlowIcon/ColorIcon
`FORM/ICON` payloads. Unrecognised structures remain `UNKNOWN`.
After downloading native outputs into the documented
`test-output/priority4-native-icons` directory,
`make test-icon-format-native-results` checks CLONEICON byte identity and
extended NewIcons/GlowIcon artwork preservation.

`make test-amiga-icon-formats` builds the existing mutation harness in
per-icon mode. Run `test_icon_formats_amiga <icon.info> <case-root>` for one
fixture, or use the retained LF-terminated
`tests/test_icon_formats.script` batch for representative classic, NewIcons
and GlowIcon/ColorIcon cases. The harness verifies exact CLONEICON bytes,
source immutability, metadata and normal/selected images; it also compares the
raw extended IFF payload after SETTOOL and SETICON, so success is not inferred
only from `GetDiskObject()`.

The expanded Amiga smoke-test script is saved as
`build/DefIconsCLI_test.script`. Run it from the Amiga build directory:

```text
Execute DefIconsCLI_test.script >RAM:DefIconsCLI-test-output.txt *><
```

For real-Amiga testing, first confirm the chosen RAM staging directory and the
harness's `CloneRoots` directory are absent. Transfer the executable, harness,
and LF-terminated smoke script with Amigent's file-upload tool; download the
transferred binaries with its file-download tool and compare SHA-256 hashes
before execution. Run the smoke script from its staging directory, then run
`test_icon_clone_amiga` only when its isolated `CloneRoots` path is absent.
Capture the smoke output in the staging directory and retrieve it with the
download tool. The recorded run used `RAM:DefIconsCLITest/`; it did not use a
shared PC drive, SSH, or FTP.

The v0.4.0 binary is cross-built for a 68000 target. The hardware harness
tests mutation only against copied icons under its unique RAM roots; the
production binary is never run with APPLY or SAVE against installed
`ENV:Sys` or `ENVARC:Sys`. See `docs/PROJECT_STATUS.md` for the full hardware
record and known fixture limitations.
Never run production APPLY or SAVE against installed `ENV:Sys` or
`ENVARC:Sys` icons during integration tests.

The following paragraphs are historical evidence for the preserved JSON
branch and are not current `main` functionality. On 19 November 2026, the
68000-target production binary's `EXPORT JSON`
command was tested at `192.168.0.86` on AmigaOS 3.2, Kickstart 47.111,
Workbench 47.5, a 68030, and a 68882. The same 2,752-byte fixture produced
107,733-byte PC and Amiga documents with identical SHA-256
`78090458fa1c866a94d0183e2938681cdbdd098cd061042c65e853ac73d7bb30` and
complete byte equality. Both documents were valid schema version 1 JSON with
all 124 types. The explicit fixture upload, executable upload, controlled
export, and separate live `ENV:deficons.prefs` export all succeeded without
modifying ENV, ENVARC, or installed preferences.

The same target subsequently verified `TYPE=` exports from the same fixture.
PC and Amiga outputs were byte-identical and valid JSON for MP3 (632 bytes,
SHA-256 `B8CF9FDFA534981D73A4B6389B6115E94621913B658BB260E4505A62DA18F570`),
GIF (697 bytes, `0472B5879BD58A14E26724489E45544917C42F30D8D23AB829F9D49F38A143DF`),
LOADMODULE (969 bytes,
`06D2AB3E9AD63F6F70005A68612FD08B3A0E532A9F7FDE83C08532C68526B014`), and
PREFS (1,333 bytes,
`05A40A1B3A2349408C1DB7873313CD45DA8F047CA099CDCD8653B9835DE6AD0C`).

The current Amigent 1.4.0 / WinUAE test environment, tool verification
boundaries, safety rules, and recommended regression workflow are documented
in [`docs/AMIGENT_1_4_TESTING_PLAN.md`](docs/AMIGENT_1_4_TESTING_PLAN.md).
Amigent 1.4 release notes describe read-only system status, loaded-object
inventory, task/stack summaries, AmigaDOS command execution, memory/disassembly,
state comparison, jobs, screen capture/diff, and WinUAE GDB/checkpoints.
Discover tools in each session; the testing plan distinguishes successful
calls from release-note claims, user-reported manual checks, and actions not
verified.
For integration work, use only the configured WinUAE target and never the
separately registered physical A600.
Case-insensitive `TYPE=Mp3` matched MP3 identically. Unknown and invalid
commands returned 10 with zero-byte stdout, and a live `TYPE=mp3` export from
the selected `ENV:` database also succeeded.

See [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md) for the recorded test
results and remaining integration limitations.

## Parser limitations

The parser accepts one Amiga hunk containing a single `HUNK_DATA` or
`HUNK_CODE` segment followed by `HUNK_END`. Recognized rule payloads are
validated and retained in the owned database representation for serialization
and INI exchange. DefIconsCLI does not independently evaluate those rules to
classify files; `TEST` uses the active native provider. Unknown actions and
unsupported framing are rejected.

Current limits are 128 KiB per database, 512 types, 128 generations, and 255
bytes per type name. Results represent the parsed database snapshot, not
necessarily a live DefIcons provider or Workbench cache. Compatibility with
additional AmigaOS versions and databases still requires testing.

## License

DefIconsCLI is licensed under the [MIT License](LICENSE).

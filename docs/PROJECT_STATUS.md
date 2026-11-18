# DefIconsCLI project status

Status date: 18 November 2026
Version: 0.4.0

Historical emulator results below are labeled as such. The prior WinUAE
target at `192.168.0.86` is obsolete; current real-hardware tests use
`192.168.11.195`.

Milestone: safe default icon assignment and Default Tool management

## Overview

DefIconsCLI is a standalone AmigaShell application in its own repository,
independent of iTidy2. It reads a DefIcons database snapshot, preferring
`ENV:deficons.prefs`, then `ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`, and reports its ordered type
hierarchy. Version 0.4.0 keeps `ENVARC:Sys` as the primary persistent icon
inventory, retains `CLONEICON`, and adds `SETICON` and `SETTOOL` for
recognized types. `LIST ICONS` and `LIST INHERITED` do not probe `ENV:`; a
specific active inspection is available through `INFO TYPE=<name>`.

An earlier examined AmigaOS 3.2-style startup configuration linked `RAM:ENV`
externally to `ENVARC:` and assigned `ENV:` to `RAM:ENV`; that historical
observation is not assumed to describe the current hardware target. The
real-hardware assignments and observed active paths are recorded below.
Older eager-copy configurations remain supported. DefIconsCLI neither
changes assignments nor bulk-copies the archive.

Only explicit `CLONEICON`, `SETICON`, or `SETTOOL` `APPLY`/`SAVE` writes an
icon; all three default to read-only DRYRUN. No command changes DefIcons
preferences, Workbench settings, or the running DefIcons process. The parser's
existing hunk and action validation has not been weakened.

## Implemented commands

- `LIST`: hierarchy in source order, with total.
- `LIST FLAT`: one type name per line, without a header or total.
- `LIST VERBOSE`: parent, one-based generation, and child status.
- `LIST ICONS`: persistent result per type, including status, source,
  logical/physical path, numeric Workbench icon type, and Default Tool.
  Active state is explicitly `NOT INSPECTED`.
- `LIST INHERITED`: persistent-scope types without a verified direct saved
  icon, including inherited/fallback/missing/error details and a count.
- `INFO TYPE=<name>`: hierarchy information and active/persistent results.
- `CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]`: clone the nearest usable
  ancestor icon, or the documented generic fallback, to
  `def_<requested-type>.info`. Omitted mode means DRYRUN.
- `SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]`:
  install a supplied complete `.info` DiskObject. Omitted mode means DRYRUN.
- `SETTOOL TYPE=<name> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]`: change
  only Default Tool and create a dedicated icon for inherited types.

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
- `src/deficons_parser.c`, `src/deficons_parser.h`: bounded parser returning
  an ordered type array with parent indexes and structured errors.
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
- Production APPLY/SAVE through the live logical ENV/ENVARC assignments was
  intentionally not attempted. The real-hardware disposable-root harness
  verifies both mutation stages, backups, metadata, source immutability, and
  replacement. The separate scratch-file test verifies ENV/ENVARC
  independence for one namespace, not general aliasing or Workbench refresh.
  Continue to keep production APPLY/SAVE tests on disposable roots.

See [README.md](../README.md) for usage and [CHANGELOG.md](../CHANGELOG.md)
for release history.

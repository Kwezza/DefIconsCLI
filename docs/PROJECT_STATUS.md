# DefIconsCLI project status

Status date: 18 November 2026
Version: 0.3.0

Milestone: safe default icon cloning

## Overview

DefIconsCLI is a standalone AmigaShell application in its own repository,
independent of iTidy2. It reads a DefIcons database snapshot, preferring
`ENV:deficons.prefs`, then `ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`, and reports its ordered type
hierarchy. Version 0.3.0 keeps `ENVARC:Sys` as the primary persistent icon
inventory and adds `CLONEICON` for creating a dedicated icon from an
inherited source. `LIST ICONS` and `LIST INHERITED` do not probe `ENV:`; a
specific active inspection is available through `INFO TYPE=<name>`.

On the examined AmigaOS 3.2-style setup, startup links `RAM:ENV` externally
to `ENVARC:` and assigns `ENV:` to `RAM:ENV`; saved files can be retrieved on
demand rather than bulk-copied at boot. The separate soft link for
`RAM:Disk.info` is unrelated. Older eager-copy configurations remain
supported. DefIconsCLI neither changes assignments nor copies the archive.

Only explicit `CLONEICON ... APPLY` or `CLONEICON ... SAVE` writes an icon;
the default mode is a read-only DRYRUN. No command changes DefIcons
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

Command names, list modes, and type names use ASCII case-insensitive matching.
Case-only ambiguous type names are rejected. Normal output goes to stdout and
diagnostics to stderr. Return codes remain 0 for success, 5 for an empty
parsed tree, 10 for invalid arguments or errors, and 20 for allocation
failure.

`CLONEICON` returns 0 for successful DRYRUN/APPLY/SAVE, 10 for invalid type,
existing destination, inaccessible path, invalid or missing source, I/O
failure, or partial SAVE, and 20 for insufficient memory.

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
  backend using DOS file operations and same-volume rename.
- `src/commands.c`, `src/commands.h`: output formatting.
- `tests/test_parser.c`: host parser fixtures.
- `tests/test_icon_resolver.c`: host resolver fixtures.
- `tests/test_icon_clone.c`: host clone-state and failure-injection fixtures.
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
make test-sample SAMPLE=C:\Amiga\Workbench\Prefs\Env-Archive\deficons.prefs
make clean
```

`make test` passes the parser, resolver/command, and clone fixtures. Clone
cases cover dry-run without writes, APPLY, SAVE with byte equality, nearest
and deep ancestor selection, generic fallback, existing active and persistent
destinations, inaccessible paths, missing/invalid sources, destination
aliases, allocation failures, and partial SAVE after a simulated second-stage
failure. The byte fixture includes Default Tool and ToolTypes markers to
detect any content change. The archived database sample is still expected to
parse as 124 types.

The v0.3.0 VBCC cross-build succeeded on the Windows host for a 68000 target.
`make test-amiga-clone` separately builds the disposable Amiga backend harness.

## Amiga integration test record

### v0.3.0 clone backend and command tests

- The 68000 executable and `test_icon_clone_amiga` harness were cross-built
  with VBCC (`+aos68k`, `-cpu=68000`) without warnings.
- After the Amiga restart restored the assigns, the production command
  `CLONEICON TYPE=zip DRYRUN` returned 0. It selected `archive` from the
  persistent scope, reported both `ENV:Sys/def_zip.info` and
  `ENVARC:Sys/def_zip.info` as absent, and made no changes.
- The Amigent harness returned 0. It copied
  `SYS:Prefs/Env-Archive/Sys/def_archive.info` into its disposable
  `RAM:DefIconsCLICloneTest/` directory, verified the full contents against
  the source, then attempted the same destination again. The existing
  destination remained unchanged, and the test directory was confirmed
  removed afterward.
- The updated Amiga smoke script returned 0. All 13 command/return-code
  checks passed, including inherited-type DRYRUN and conflicting-mode
  rejection; no `FAIL:` lines were present.
- No APPLY or SAVE was run against `ENV:Sys` or `ENVARC:Sys`. Actual writes
  through the live assignments, including external-hardlink materialisation
  behavior, remain unverified. The implementation and smoke script did not
  change assignments, but separate Amigent commands did, as recorded below.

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

### Initial v0.2.0 smoke run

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

### Post-reset ENV: and ENVARC: listing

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

### v0.2.1 archive-first integration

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
- The emulator observation supports on-demand materialisation for this
  configuration, but the RAM-handler's full external-hardlink behavior and
  other startup configurations were not exhaustively tested. The local DOS
  AutoDocs describe generic `MakeLink`; the supplied ENV/ENVARC design note
  and focused emulator probe provide the relevant external-hardlink evidence
  for this setup.
- The generic fallback policy is intentionally explicit but not verified as
  the operating system's universal fallback behavior.
- Parser compatibility remains tested against the archived sample and one
  Amiga database only; the accepted `HUNK_CODE` variation is not confirmed
  against a live database.
- Rules are not retained, interpreted, or evaluated. Icon writing is limited
  to creating a new dedicated `.info` file through CLONEICON; overwrite,
  icon editing, and preference writing are not implemented.
- Production APPLY/SAVE integration against logical ENV/ENVARC paths remains
  unverified. The disposable Amiga harness verifies the copy backend and
  non-overwriting rename only. Milestone 0.3 remains open.

See [README.md](../README.md) for usage and [CHANGELOG.md](../CHANGELOG.md)
for release history.

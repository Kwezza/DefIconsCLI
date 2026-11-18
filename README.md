# DefIconsCLI

DefIconsCLI is a standalone, read-only AmigaShell utility for inspecting the
type hierarchy in `ENV:deficons.prefs` and the default icons associated with
those types. If the active database is unavailable, it tries
`ENVARC:deficons.prefs` and then `SYS:Prefs/Env-Archive/deficons.prefs`.
It does not depend on iTidy2 at build or runtime.

## Status

Version 0.2.1 implements:

- `LIST`, `LIST FLAT`, and `LIST VERBOSE` for the DefIcons hierarchy.
- Archive-first `LIST ICONS` for persistent icon ownership and resolution.
- `LIST INHERITED` for types without a direct persistent icon.
- `INFO TYPE=<name>` for hierarchy information, icon resolution, icon type,
  Default Tool, logical and physical paths, and active-versus-persistent
  association comparison.
- Bounded parsing and resolution that uses the parsed parent indexes, not a
  hard-coded file-type hierarchy.

The application does not write DefIcons preferences, icons, Default Tools,
Workbench settings, or the running DefIcons process. Icon inspection uses
`icon.library` read operations only.

## Requirements and build

- AmigaOS 3.2 or compatible, with a DefIcons database available through
  `ENV:`, `ENVARC:`, or `SYS:Prefs/Env-Archive`.
- VBCC configured for the `aos68k` target and AmigaOS NDK headers/libraries.
- `make`; `gcc` is used for host tests.

The Makefile targets 68000 for classic 68k compatibility. From this directory:

```text
make
make test
make test-sample SAMPLE=C:\Amiga\Workbench\Prefs\Env-Archive\deficons.prefs
make clean
```

The Amiga executable is written to `build/DefIconsCLI`. Host tests cover the
parser and the path-resolution algorithm. `make clean` removes generated
objects and test binaries but preserves the Amiga smoke-test script.

## Commands

```text
DefIconsCLI LIST
DefIconsCLI LIST FLAT
DefIconsCLI LIST VERBOSE
DefIconsCLI LIST ICONS
DefIconsCLI LIST INHERITED
DefIconsCLI INFO TYPE=<name>
```

`LIST` prints the indented hierarchy; `FLAT` prints one type name per line;
`VERBOSE` includes parent, one-based generation, and child status. These three
commands retain their 0.1.0 behavior and do not require `icon.library`.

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
both icon scopes. This explicitly requested active inspection opens only the
selected type and any needed ancestors/fallbacks through `ENV:`. On systems
using an external hardlink from `ENV:` to `ENVARC:`, such access may
materialise an archived file in the active RAM environment. The output
distinguishes the logical path from the physical path and physical scope.

The active/persistent association comparison checks resolution status,
selected source type, Workbench icon type, and Default Tool. It deliberately
ignores logical/physical path and storage scope. It does not compare file
bytes, ToolTypes, stack size, image data, or other icon contents. Missing,
uninspectable, or fallback-backed results are `NOT COMPARABLE`, not evidence
that two icons are identical or that the active scope was available.

The ACTIVE database is preferred. If it is unavailable, the selected saved
snapshot is printed and a diagnostic is sent to standard error. Icon lookup
similarly falls back to `SYS:Prefs/Env-Archive/Sys/` when the requested scope
root is unavailable. Any result supplied by that saved directory is
explicitly marked `PERSISTENT FALLBACK`; it is not evidence of the live
Workbench icon.

Type names are matched using ASCII case-insensitive comparison, consistent
with the command names. If a database contains names that collide under that
comparison, lookup fails as ambiguous rather than selecting one.

## ENV: and ENVARC: behavior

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

- `0` (`RETURN_OK`): command completed; a missing icon is a valid result.
- `5` (`RETURN_WARN`): database parsed but contained no types.
- `10` (`RETURN_ERROR`): invalid arguments, unknown/ambiguous type, file
  access or format error, unreliable icon inspection, or output error.
- `20` (`RETURN_FAIL`): insufficient memory.

Diagnostics go to standard error; normal output goes to standard output.

## Tests and Amiga integration

Run the host tests with `make test`. They use synthetic hierarchy and icon
fixtures and cover direct, inherited, nearest-ancestor, fallback, missing,
error, case-insensitive lookup, cache, parent-cycle behavior, archive-first
listing, distinct logical/physical paths, and metadata comparison semantics.

The expanded Amiga smoke-test script is saved as
`build/DefIconsCLI_test.script`. Run it from the Amiga build directory:

```text
Execute DefIconsCLI_test.script >RAM:DefIconsCLI-test-output.txt *><
```

The v0.2.1 binary is cross-built for a 68000 target. See
`docs/PROJECT_STATUS.md` for the current host and Amiga test records,
including the observed `ENV:Sys` before/after probe, smoke-test return codes,
and any remaining limitations. Emulator checks did not change assignments,
icons, preferences, or Default Tools.

See [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md) for the recorded test
results and remaining integration limitations.

## Parser limitations

The parser accepts one Amiga hunk containing a single `HUNK_DATA` or
`HUNK_CODE` segment followed by `HUNK_END`. Recognized rule payloads are
validated and skipped, not retained, interpreted, or evaluated. Unknown
actions and unsupported framing are rejected.

Current limits are 128 KiB per database, 512 types, 128 generations, and 255
bytes per type name. Results represent the parsed database snapshot, not
necessarily a live DefIcons provider or Workbench cache. Compatibility with
additional AmigaOS versions and databases still requires testing.

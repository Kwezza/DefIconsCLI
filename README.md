# DefIconsCLI

DefIconsCLI is a standalone AmigaShell utility for inspecting the type
hierarchy in `ENV:deficons.prefs` and the default icons associated with those
types. Version 0.7.0 adds the read-only `CHECK` diagnostic command alongside
offline recognition-definition `REPLACE`, positioned import, leaf-type `DELETE`, safe
`SETICON` and `SETTOOL` management for recognized types, inherited `.info`
cloning, and offline `IMPORT JSON` merging. If the active database is unavailable, it tries
`ENVARC:deficons.prefs` and then `SYS:Prefs/Env-Archive/deficons.prefs`.
It does not depend on iTidy2 at build or runtime.

## Status

Version 0.7.0 implements:

- `CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` for a read-only
  database, persistent icon, inheritance, DiskObject, ToolTypes, and Default
  Tool diagnostic.
- `LIST`, `LIST FLAT`, and `LIST VERBOSE` for the DefIcons hierarchy.
- `EXPORT JSON` for a deterministic, read-only JSON representation of the
  complete database or one portable type definition, with optional
  `DATABASE=<path>` input selection.
- `IMPORT JSON` for strict validation and offline FIRST/LAST/BEFORE/AFTER
  placement of one portable `DefIconsType` into a separate, newly created
  preferences file.
- `IMPORT JSON ... REPLACE` for replacing only an existing type's recognition
  record while preserving its spelling, position, hierarchy, and descendants.
- `DELETE TYPE=<name>` for offline removal of one leaf definition into a
  separate, newly created preferences file.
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
- `SETTOOL TYPE=<name> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]` to change
  only a type's Default Tool, creating a dedicated child icon when needed.
- Bounded parsing and resolution that uses the parsed parent indexes, not a
  hard-coded file-type hierarchy.

`CLONEICON` copies the source `.info` file as opaque bytes and never overwrites
an existing destination. `SETICON` and `SETTOOL` use icon.library DiskObjects
and staged replacement; they never edit pixels or generate artwork.
`IMPORT JSON`, `REPLACE`, and `DELETE` write only an explicitly named output database.
They do not install or activate it and never overwrite an existing output.
No command installs recognition rules or changes Workbench settings.

## Requirements and build

- Workbench with `workbench.library` version 47 or newer, with a DefIcons
  database available through
  `ENV:`, `ENVARC:`, or `SYS:Prefs/Env-Archive`.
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

Every command accepts the invocation-local `UNSAFE` switch:

```text
DefIconsCLI LIST UNSAFE
DefIconsCLI CHECK DATABASE=RAM:test.prefs UNSAFE
DefIconsCLI EXPORT JSON DATABASE=RAM:test.prefs UNSAFE
DefIconsCLI IMPORT JSON FILE=RAM:flac.json OUTPUT=RAM:new.prefs UNSAFE
```

Without `UNSAFE`, an unsupported or missing Workbench library is diagnosed on
stderr and the command returns 10 before loading a database, resolving an icon,
importing JSON, or performing another application operation. With `UNSAFE`,
DefIconsCLI emits a prominent stderr warning that the program may crash or
reset the Amiga and then continues. The override exists only for that process
invocation; it never changes preferences or persistent configuration and does
not bypass argument, API-version, database, JSON, output, alias, verification,
rollback, DRYRUN, APPLY, SAVE, or REPLACE protections.

Workbench V40 through V46 are not supported. In particular, historical
AmigaOS 3.1 tests reproduced illegal-instruction resets during empty-database
handling and valid JSON import. Explicitly authorised 24 November 2026
`UNSAFE` tests on OS 3.1 also reset during an ordinary 124-type LIST
(`8000 0004`, task `00201620`) and a valid JSON import (`8000 0004`, task
`002F1244`), before controlled return codes or output completion. The startup
guard prevents ordinary use on that installation but does not diagnose or fix
the underlying crash causes.

The Makefile targets 68000 for classic 68k compatibility. From this directory:

```text
make
make test
make test-json
make test-json-import
make test-merge
make test-amiga-serializer
make test-amiga-json
make test-amiga-json-import
make test-amiga-merge
make prepare-68000-test-fixtures
make test-sample SAMPLE=C:\Amiga\Workbench\Prefs\Env-Archive\deficons.prefs
make test-amiga-clone
make clean
```

The AmigaOS 3.2 native regression suite and repeat workflow are documented in
`docs/DEFICONS_68000_MANUAL_TESTS.md`. It is deliberately run from AmigaShell
rather than through Amigent. After a run, validate return codes, JSON,
repeated outputs and known binary hashes with:

```text
make analyze-amiga-regression RUN=test-output\amiga-68000\<RUNID>
```

The current production baseline report is
`AMIGAOS32_REGRESSION_REPORT.md`.

The Amiga executable is written to `build/DefIconsCLI`. Host tests cover the
parser, resolver, clone planning/copy outcomes, the byte-identical DefIcons
serializer round trip, strict JSON import, merge semantics, and import command
arguments, plus the Workbench version matrix, missing-library handling, UNSAFE
policy, stream separation and retained API guards. The production executable includes the same serializer, JSON
importer, merge engine and JSON exporter used by the host utilities:

```text
build\deficons_export_json.exe tests\DefIconsSetting test-output\deficons.json
build\deficons_export_json.exe tests\DefIconsSetting test-output\mp3.json TYPE=mp3
```

Existing output requires an explicit `--overwrite` option. `make test-json`
validates both schemas, all 124 sample types, representative targeted types,
recognition operands, hierarchy, determinism, serializer equivalence, lookup
failures, and CLI failure behavior. The exporter is part of the production
Amiga executable. JSON export has no import, rule-editing, or database-writing
functionality; see
`docs/DEFICONS_JSON_EXPORT_DESIGN.md`.

The separate host validator accepts the portable schema and never writes a
preferences database:

```text
build\deficons_validate_json.exe tests\fixtures\flac.json
build\deficons_validate_json.exe --show-hex tests\fixtures\flac.json
```

`make test-json-import` checks exact record reconstruction for the FLAC
reference and all 124 archived types, plus strict malformed-input rejection.
The reusable importer is linked into the production Amiga executable; see
`docs/DEFICONS_JSON_IMPORT_DESIGN.md`.

The separate merge utility validates an existing database and imported type,
then inserts the type at the selected child position into a new preferences file:

```text
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE --overwrite
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE BEFORE=wav
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE AFTER=wav
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE REPLACE
build\deficons_merge_json.exe tests\DefIconsSetting tests\fixtures\flac.json test-output\deficons-with-flac.prefs
```

It refuses input aliases, existing output without `--overwrite`, and `ENV:`
or `ENVARC:` destinations. Writes are staged in a temporary output and renamed
only after serialization and revalidation. `make test-merge` proves that the
archived 124-type database becomes a valid 125-type database while all
existing records, relationships, and recognition rules remain unchanged.
The portable merge module is used by both the host utility and the production
`IMPORT JSON` command; see `docs/DEFICONS_MERGE_DESIGN.md`.
`make clean` removes generated objects and test binaries but preserves the
Amiga smoke-test script.

## Commands

```text
DefIconsCLI EXPORT JSON
DefIconsCLI EXPORT JSON TYPE=<name>
DefIconsCLI EXPORT JSON DATABASE=<path>
DefIconsCLI EXPORT JSON TYPE=<name> DATABASE=<path>
DefIconsCLI IMPORT JSON FILE=<json-file> OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> DATABASE=<source-prefs-file> OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> FIRST OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> LAST OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> BEFORE=<type> OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> AFTER=<type> OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> REPLACE OUTPUT=<prefs-file>
DefIconsCLI IMPORT JSON FILE=<json-file> REPLACE DATABASE=<source-prefs-file> OUTPUT=<prefs-file>
DefIconsCLI DELETE TYPE=<name> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> DATABASE=<source-prefs-file> OUTPUT=<new-prefs-file>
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
DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]
DefIconsCLI SETTOOL TYPE=<name> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]
```

`IMPORT JSON` validates one `DefIconsType`, reads and validates a source
database, resolves its parent, and inserts the type at the selected direct-child
position. FIRST and LAST select the parent's first or final child. BEFORE and
AFTER require an unambiguous existing immediate sibling under that same parent;
AFTER a sibling places the new type after the sibling's complete descendant
subtree. Omitted positioning is LAST. Without `DATABASE`, source selection is the same
ENV/ENVARC/SYS search used by `EXPORT JSON`. The selected source is reported
on standard error; normal JSON-export output remains uncontaminated.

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
It accepts only an existing leaf type; parent definitions, unknown or
ambiguous names, and a deletion that would leave an empty database are
rejected. It preserves all remaining raw recognition records, parent
relationships, and relative ordering, then validates the serialized database
before writing. It removes no default icon, Default Tool, ToolType, artwork,
or other icon metadata, and does not require `icon.library`.

The merge preserves every existing record, regenerates hierarchy transitions,
serializes and reparses the complete output, then creates the requested file
through a private temporary directory in the destination drawer. The
destination must not already exist. Paths into `ENV:`, `ENVARC:`, their
assigned physical roots, and known installed `deficons.prefs` locations are
rejected. Input/output aliases are also rejected. Temporary data is removed
on failure. The final same-volume `Rename` is relied on to refuse a concurrent
existing destination; filesystem-wide atomicity is not promised.

Before ordinary insertion, `IMPORT JSON` and the host merge utility scan the selected
source database and imported recognition record for an operand whose displayed
representation requires more than 80 characters. Printable bytes count as one,
quotes and backslashes as two, and control/non-ASCII bytes as four (`\xHH`).
Either input is rejected with the type, opcode, byte offset, and measured
escaped length. Every incompatible operand is reported before rejection.
There is no override because the limit protects against a
reproduced AmigaOS 3.2 DefaultIcons Advanced Settings crash pattern rather
than expressing a binary-format limit.

This check does not change parsing, `LIST`, `INFO`, or `EXPORT JSON`; unusual
rules remain readable and exportable when structurally valid. The separate
80-character policy is twice the 40-character maximum observed in the native
OS3.2 fixture and is intentionally separate from raw operand-length limits.

All offline database-writing commands reject existing outputs, source
aliases, protected `ENV:`/`ENVARC:` destinations, and known installed
preferences paths. They stage and verify bytes before and after the final
rename. These commands do not change installed preferences, activate a
database, or claim filesystem-wide atomicity. Deleting and reimporting a
type may change its sibling position because `IMPORT JSON` inserts it as the
last child; recognition precedence is therefore not guaranteed to remain
unchanged unless the original position is restored with FIRST, LAST, BEFORE,
or AFTER.

`IMPORT JSON` produces no installed-preferences change, does not activate the
result, and implements no APPLY, SAVE, or automatic replacement.
It is an offline database generator:

```text
DefIconsCLI IMPORT JSON FILE=RAM:flac.json OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT JSON FILE=RAM:flac.json DATABASE=RAM:DefIconsSetting OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT JSON FILE=RAM:flac.json DATABASE=RAM:DefIconsSetting BEFORE=wav OUTPUT=RAM:merged-deficons.prefs
DefIconsCLI IMPORT JSON FILE=RAM:flac-corrected.json REPLACE DATABASE=RAM:with-flac.prefs OUTPUT=RAM:corrected-deficons.prefs
```

On 19 November 2026, the 68000 production executable merged the checked FLAC
fixture into `tests\DefIconsSetting` on real Amiga hardware. Both the explicit
database and normal default selection produced 2,776 bytes with SHA-256
`18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
The original 2,752-byte database and 644-byte JSON fixture remained unchanged.

`EXPORT JSON` writes to standard output with no banner or status text. Without
`TYPE`, it retains the complete `DefIcons` schema exactly as before. With
`TYPE`, it emits one portable `DefIconsType` definition containing the exact
name, required parent name, and complete ordered recognition action sequence.
The latter excludes source offsets, indexes, hierarchy transition bytes, icon
associations, and database metadata. Raw operand bytes and the explicit final
`END` action are retained.

Type lookup is ASCII case-insensitive; case-only collisions fail as ambiguous.
Parents and children are references or context, not recursively exported.
A macroclass exports only its own rules. Unknown types are reported on stderr
before any JSON is written.

The normal input selection is `ENV:deficons.prefs`, then
`ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`. An explicit `DATABASE` performs one
read-only lookup without fallback.

```text
DefIconsCLI EXPORT JSON >RAM:DefIcons.json
DefIconsCLI EXPORT JSON TYPE=mp3 >RAM:mp3.json
DefIconsCLI EXPORT JSON DATABASE=RAM:DefIconsSetting >RAM:DefIcons.json
DefIconsCLI EXPORT JSON TYPE=mp3 DATABASE=RAM:DefIconsSetting >RAM:mp3.json
```

On AmigaOS shells, `>` redirects the normal output stream; use the shell's
`*>` operator as well when a separate diagnostic file is required.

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
| `EXPORT JSON` | Supported | Same fallback |
| `IMPORT JSON` / `DELETE` | Supported as the offline source database | Same fallback; output is separate |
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
resolve to the same target, the command refuses to write. APPLY also requires
both destinations to resolve, so that an aliased persistent target cannot be
modified through the active path.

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
```

Omitting the mode means `DRYRUN`. DRYRUN does not call the mutation writer,
but resolving an effective icon through an on-demand `ENV:` handler may
materialize that icon in the active RAM cache. `APPLY` writes only to the active
`ENV:Sys/def_<type>.info`; `SAVE` writes and verifies `ENVARC:Sys` first,
then activates the icon in `ENV:Sys`, preserving each scope's Default Tool
independently when `PRESERVETOOL` is selected. Both roots are checked
before writes, and aliased active/persistent roots are refused. A partial
SAVE is reported as an error with the two stage results shown separately.

If either target already exists, both commands refuse unless `REPLACE` is
explicit. Before replacement, the old `.info` is copied into a uniquely
created sibling backup directory as `original.info`; the backup is byte-
verified and retained after success. The new icon is staged through
icon.library, loaded again for verification, and installed by same-volume
rename. If installation or verification fails, the old destination is
restored when safe. Keep the reported backup until the new icon has been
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
For inherited types it writes a dedicated `def_<type>.info`, never its
ancestor. Artwork, selected artwork, ToolTypes, icon type, stack size, and
other DiskObject metadata are preserved by the icon.library round-trip and
were compared in the disposable hardware harness. Production post-write
verification reloads the icon and checks the requested Default Tool; it does
not independently compare every metadata field. AmigaDOS paths with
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
- `5` (`RETURN_WARN`): CHECK found warnings or unverified conditions, or a
  read-only command parsed a valid empty database.
- `10` (`RETURN_ERROR`): invalid arguments, unknown/ambiguous type, file
  access or format error, a CHECK error, unreliable icon inspection, or
  output error. It is also used when the installed Workbench is below V47
  (or `workbench.library` cannot be opened) and `UNSAFE` was not supplied.
- `20` (`RETURN_FAIL`): insufficient memory.

For `CLONEICON`, `0` means DRYRUN preflight, APPLY, or SAVE completed;
`10` means an existing destination, invalid/missing source, path/I/O error,
or partial SAVE; `20` means insufficient memory. A partial SAVE is never
reported as success.

For `SETICON` and `SETTOOL`, return code 0 means the plan or requested
operation completed. Existing destinations without `REPLACE`, invalid or
missing sources, failed backups, write/verification errors, rollback errors,
and partial SAVE return 10. Insufficient memory returns 20. A missing
SETTOOL executable is reported as a warning and does not prevent success.

`EXPORT JSON` returns 0 after a complete flush, 5 for a valid empty database,
10 for invalid arguments, input/parse/output errors, and 20 for insufficient
memory.

`CHECK` validates the persistent `ENVARC:Sys` inventory and its documented
`SYS:Prefs/Env-Archive/Sys` fallback. It reuses the production parser and
resolver, never scans for orphaned `def_*.info` files, and never writes,
repairs, deletes, launches, or refreshes anything. A successful inherited or
generic-fallback icon is not a warning. Direct and effective inherited
icons are decoded once through the resolver cache, and Default Tool paths
shared by multiple types are checked once. Absolute and assign-based paths
are opened read-only; bare command names and inaccessible locations are
reported as unverified rather than incorrectly missing. Existence does not
prove that a Default Tool is executable or will launch.

DiskObject inspection is limited to values exposed safely by `icon.library`:
recognized Workbench icon type, Default Tool, and bounded ToolTypes traversal.
It deliberately does not perform pixel artwork validation or interpret custom
ToolTypes as paths. Filesystem reads can materialize environment-backed data
according to the operating-system assignment in use, but CHECK does not
change assignments or write installed preferences/icons.

Diagnostics go to standard error; normal output goes to standard output.

## Tests and Amiga integration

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

On 19 November 2026, the 68000-target production binary's `EXPORT JSON`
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
validated and skipped, not retained, interpreted, or evaluated. Unknown
actions and unsupported framing are rejected.

Current limits are 128 KiB per database, 512 types, 128 generations, and 255
bytes per type name. Results represent the parsed database snapshot, not
necessarily a live DefIcons provider or Workbench cache. Compatibility with
additional AmigaOS versions and databases still requires testing.

# DefIconsCLI Command List

This document describes the public commands implemented by the production
`DefIconsCLI` executable. The authoritative parser and dispatch are in
`src/main.c` and `src/deficons_workbench.h`.

## General behaviour

- Command names, command modes and recognition-type names are
  case-insensitive.
- Invoking `DefIconsCLI` with no arguments, or with whitespace only, prints a
  short introduction to standard output and returns success without asking
  for a command.
- `DefIconsCLI HELP` is case-insensitive and prints the complete command
  reference. Interactive HELP pages only when input and output are both
  interactive. Headings use the Amiga console white/bold sequences, command
  syntax is bold, and the pager prompt is reversed/italic. Redirected HELP
  is complete, unstyled and prompt-free. Blank invocation and HELP do not
  open a database or perform the Workbench compatibility check.
- Keywords may be supplied in ReadArgs-compatible order. Quote a path or value
  containing spaces, for example
  `FILE="Work:Backup Files/DefIcons.prefs"` or `VALUE="A = B C"`.
- Unless `DATABASE=<path>` is supplied, database-reading commands search
  `ENV:DefIcons.prefs`, then `ENVARC:deficons.prefs`, and finally
  `SYS:Prefs/Env-Archive/deficons.prefs`.
- An explicit `DATABASE` selects an independent source for inspection and
  offline hierarchy editing. For `RESTORE`, it instead selects one independent
  destination. `TEST` and the icon-management commands do not accept it.
- `UNSAFE` is accepted by every public operational command except `TEST`. It
  overrides only the Workbench V47 compatibility floor for that invocation.
  It does not bypass argument, path, data, overwrite, transaction or rollback
  protections. HELP and the no-argument introduction bypass compatibility
  checks and do not accept command options.
- `DRYRUN`, `APPLY`, `SAVE` and, where supported, `OUTPUT` are mutually
  exclusive. Modes and defaults differ between command families; see the
  command-mode matrix below.
- Duplicate keyword arguments, options with unexpected values, missing
  keyword values and unsupported command combinations are rejected.
- Normal command data is written to the DOS output handle. Diagnostics use the
  DOS V47 error handle when available and otherwise fall back to the C
  diagnostic stream. Process-local DOS requesters are suppressed, so an
  unavailable volume is reported as an error or unverified path instead of
  unexpectedly opening an interactive requester. This is not a timeout
  guarantee for arbitrary filesystem operations.
- The 1.0 supported platform is AmigaOS 3.2 with Workbench V47. Later
  Workbench major versions pass the compatibility floor but are unverified.
  The operational-command floor is subject to `UNSAFE` where accepted.
  `SETICON` and `SETTOOL` additionally require icon.library V44 or later.
  `TEST` requires the native V47-compatible DefIcons provider.

## Command summary

| Command | Syntax | What it does |
|---|---|---|
| `HELP` | `DefIconsCLI HELP` | Displays the grouped command reference. Interactive output is paged; redirected output has no prompts. |
| `LIST` | `DefIconsCLI LIST [DATABASE=<path>]` | Displays the selected database as an indented type hierarchy. |
| `LIST FLAT` | `DefIconsCLI LIST FLAT [DATABASE=<path>]` | Prints one type name per line, without a report header or hierarchy details. Suitable for redirection. |
| `LIST VERBOSE` | `DefIconsCLI LIST VERBOSE [DATABASE=<path>]` | Displays the hierarchy with parent, generation and child status. |
| `LIST ICONS` | `DefIconsCLI LIST ICONS [DATABASE=<path>]` | Resolves the persistent effective icon, icon type and Default Tool for every type. |
| `LIST INHERITED` | `DefIconsCLI LIST INHERITED [DATABASE=<path>]` | Lists types whose persistent effective icon is inherited rather than dedicated. |
| `INFO` | `DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]` | Reports hierarchy, active and persistent icon resolution, icon types, Default Tools, application ToolTypes, duplicate-key summary and source paths. Graphical payloads are not printed. |
| `CHECK` | `DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` | Runs the selected read-only database, icon, inheritance, DiskObject, ToolType and Default Tool checks. The detailed positional form is `CHECK VERBOSE`; omit it for the compact form. |
| `CHECK ALL` | `DefIconsCLI CHECK ALL [VERBOSE\|QUIET]` | Independently checks active and persistent recognition databases, their semantic relationship, associated icons and Default Tools, and recognised transaction recovery artifacts. It does not repair anything or inspect unrelated orphan defaults. |
| `EXPORT INI` | `DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]` | Writes DefIcons INI version 1 to standard output. Omit `TYPE` for the complete ordered database; supply it for one portable type definition. |
| `IMPORT INI` | `DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<path>] [REPLACE\|FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Imports `Scope=Type`, or reconstructs a complete `Scope=Database`. A complete database requires `REPLACE` and no positioning switch. The omitted mode is `DRYRUN`. |
| `DELETE` | `DefIconsCLI DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Removes one existing leaf, or with `RECURSIVE` an existing subtree. Associated icon files are not removed. |
| `MOVE` | `DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>] [FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Repositions or reparents a type and its complete subtree. Supply at least `PARENT` or one position. |
| `RENAME` | `DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Renames one recognition type while retaining its rules, hierarchy position and descendants. Associated icon names are unchanged. |
| `BACKUP` | `DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]` | Validates and copies the selected recognition database byte-for-byte to a new protected-path-checked recovery file. |
| `RESTORE` | `DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN\|APPLY\|SAVE]` | Validates a database backup and previews, creates or transactionally replaces the selected destination. See the RESTORE-specific modes below. |
| `TEST` | `DefIconsCLI TEST <filename> [EXPECT <type>]` | Identifies one file through the active native provider and reports effective active and persistent icon metadata. `EXPECT` makes a different result a warning. |
| `CLONEICON` | `DefIconsCLI CLONEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Creates a dedicated default icon from the nearest usable inherited icon or supported generic fallback. It is byte-preserving and never overwrites. |
| `SETICON` | `DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN\|APPLY\|SAVE] [REPLACE] [USESOURCE]` | Installs supplied artwork and icon structure. By default it preserves each destination scope's effective Default Tool and application ToolTypes while taking graphical payload metadata from the supplied icon. |
| `SETTOOL` | `DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>\|CLEAR} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Sets or clears a dedicated icon's Default Tool. Other icon data and ToolTypes are retained. |
| `DELETEICON` | `DefIconsCLI DELETEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Removes only a dedicated default icon from the selected scope(s); recognition data is unchanged. |
| `BACKUPICON` | `DefIconsCLI BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE\|PERSISTENT\|EFFECTIVE] [REPLACE]` | Copies one resolved `.info` file byte-for-byte. `EFFECTIVE` is the default; inherited sources are reported with their true origin type. |
| `RESTOREICON` | `DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Restores a validated complete icon backup byte-for-byte, including artwork and DiskObject metadata. |
| `SETTOOLTYPE` | `DefIconsCLI SETTOOLTYPE TYPE=<name> KEY=<key> {VALUE=<value>\|FLAG\|ENABLE\|DISABLE} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Adds or modifies one application ToolType, or changes its enabled state. |
| `DELETETOOLTYPE` | `DefIconsCLI DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Removes one enabled or disabled application ToolType. A missing key is a no-op. |

## Command-mode matrix

| Command family | Default | `DATABASE` and source | `OUTPUT` / destination | Existing destination |
|---|---|---|---|---|
| `IMPORT INI`, `DELETE`, `MOVE`, `RENAME` | `DRYRUN` | No `DATABASE`: installed active database. With `DATABASE`: that independent source. | `OUTPUT` creates a separate file from the selected source. `APPLY` updates active `ENV:DefIcons.prefs`; `SAVE` updates persistent then active. | Offline outputs and backups must be new. Direct installed edits transact replacement internally. `DATABASE` cannot accompany `APPLY` or `SAVE`. |
| `RESTORE` | Legacy installed restore when omitted | `FILE` is always the backup source. | No `DATABASE`: `DRYRUN` previews installed persistent and active destinations; `APPLY` selects active; `SAVE` and legacy select persistent then active. With `DATABASE`, all accepted modes select that one independent destination. | Replacement is intentional. The backup may not alias a destination. |
| `CLONEICON` | `DRYRUN` | Inherited/effective active icon for `APPLY`; persistent effective source for `SAVE` | `APPLY` creates only the active dedicated icon. `SAVE` creates persistent and active dedicated copies. | Never overwrites. |
| `SETICON`, `SETTOOL`, `SETTOOLTYPE`, `DELETETOOLTYPE` | `DRYRUN` | `APPLY` starts from active effective metadata; `SAVE` starts from persistent effective metadata for its persistent stage. | `APPLY` changes active `ENV:Sys`; `SAVE` changes persistent then active. | `REPLACE` is required before changing an existing dedicated target, including a `DRYRUN` preview. A change may create a dedicated icon from inherited metadata without deleting its parent. |
| `DELETEICON` | `DRYRUN` | Dedicated icons only | `APPLY` removes only active; `SAVE` removes persistent and active. | `REPLACE` is not accepted. `APPLY` is refused if a persistent dedicated icon exists, because that icon can be materialised on demand. |
| `RESTOREICON` | `DRYRUN` | `FILE` is the complete icon source | `APPLY` restores active; `SAVE` restores persistent then active. | `REPLACE` is required before an existing active target is replaced by `APPLY`, or either existing target by `SAVE`. `DRYRUN` can preview without `REPLACE`. |
| `BACKUP`, `BACKUPICON` | Immediate copy operation | `BACKUP` reads the selected database. `BACKUPICON` reads active, persistent or effective icon scope. | The `FILE` value is the new output. | The output must be new unless `BACKUPICON REPLACE` is explicit. `BACKUP` has no replace option. |

### Database editing: `DRYRUN`, `APPLY`, `SAVE` and `OUTPUT`

For `IMPORT INI`, `DELETE`, `MOVE` and `RENAME`:

- `DRYRUN` serialises and revalidates the proposed database, reports the
  intended result and makes no installed or output-file change. Without
  `DATABASE`, its source is `ENV:DefIcons.prefs`.
- `OUTPUT=<path>` creates a new offline database from the selected source.
  The source and destination may not alias, existing output is refused, and
  protected active, persistent, archive and system paths are refused.
- `APPLY` reads and transactionally changes the installed active database. The
  change is temporary and may disappear after a restart. `APPLY` is refused if
  `ENV:DefIcons.prefs` and `ENVARC:deficons.prefs` resolve to the same physical
  database, because active-only storage cannot then be guaranteed; use
  `SAVE` or separate the assignments.
- `SAVE` first writes persistent storage and then synchronises active storage.
  If the two destinations resolve physically to the same database, it is
  updated once. It reads the current active database as its source, so it can
  make existing session-only recognition changes permanent as well as apply
  the requested edit. The pre-save active/persistent-difference report warns
  when this is occurring.
- `DATABASE` is valid with `OUTPUT` and `DRYRUN`, but not with `APPLY` or
  `SAVE`.
- A requested result that is already present is reported without an
  unnecessary rewrite. During `SAVE`, active and persistent content are
  compared separately so a divergent persistent copy can still be
  synchronised.

### RESTORE modes

- **Omitted mode writes immediately.** Without `DATABASE`, it retains the
  historical installed-database behaviour: persistent storage is restored
  first and active storage is synchronised. With `DATABASE`, only the
  specified destination is written. It is not a preview; use explicit
  `DRYRUN` first when a non-writing check is required.
- `DRYRUN` validates the backup and destination set and performs no write.
- `APPLY` selects only `ENV:DefIcons.prefs` when `DATABASE` is absent.
- `SAVE` selects `ENVARC:deficons.prefs`, then `ENV:DefIcons.prefs`, when
  `DATABASE` is absent.
- `DATABASE=<path>` selects exactly one independent destination. The parser
  accepts omitted mode, `DRYRUN`, `APPLY` or `SAVE`, but the destination remains
  that one explicit path; the active/persistent pair is not selected. If the
  explicit path resolves to the installed active database, it uses the active
  lazy-ENV transaction path. Ordinary explicit RAM: or persistent-volume files
  retain ordinary file transaction behaviour.
- The source is validated as a parseable DefIcons database before staging.
  Existing destinations are deliberately replaced; staged bytes are verified,
  failures roll back committed stages where possible, and retained recovery
  files are identified if rollback is incomplete.

### Icon modes

`DRYRUN` validates the source and selected destinations and reports the plan.
`APPLY` affects `ENV:Sys`. `SAVE` affects `ENVARC:Sys` first and then `ENV:Sys`.
An active and persistent destination that physically aliases is refused rather
than being treated as two independent stages.

The icon baselines are operation-specific:

- `CLONEICON DRYRUN` and `SAVE` resolve the persistent source; `APPLY` resolves
  the active source.
- `SETICON APPLY` preserves metadata from the active effective resolution or
  existing active dedicated icon. `SETICON SAVE` uses the persistent effective
  resolution or dedicated persistent icon for its persistent stage, and the
  active effective or existing active dedicated icon for the active stage.
  The supplied icon still provides the artwork and graphical metadata unless
  `USESOURCE` is selected.
- `SETTOOL`, `SETTOOLTYPE` and `DELETETOOLTYPE` use the active effective icon
  for `APPLY` and the persistent effective icon for the persistent part of
  `SAVE`. Their active stage uses the scope's resulting dedicated/effective
  state while changing only the fields belonging to that command.
- `RESTOREICON` has no metadata merge baseline: its validated backup bytes are
  the complete source.
- `DELETEICON` identifies the destination after resolving the relevant
  dedicated icon and expected parent inheritance; it has no merged metadata
  source.

Consequently, an icon `SAVE` does not copy unrelated temporary `APPLY`
metadata into persistent storage merely because that metadata is currently
active.

## Hierarchy and INI editing

### `IMPORT INI`

- `Scope=Type` imports one portable recognition definition. With no position it
  is inserted as the last child of its INI parent.
- `FIRST` and `LAST` select the parent's first or last child.
- `BEFORE=<type>` and `AFTER=<type>` require an unambiguous immediate sibling.
  `AFTER` places the imported type after that sibling's complete subtree.
- `REPLACE` for a type replaces only its recognition record. It preserves the
  stored spelling, parent, hierarchy position, children and descendants. It
  cannot be combined with positioning.
- `Scope=Database` is a complete ordered reconstruction rather than a single
  type merge. It requires explicit `REPLACE`, rejects every positioning switch,
  and otherwise follows the same DRYRUN, OUTPUT, APPLY or SAVE destination
  rules as other database edits. Without an explicit destination mode the
  operation is DRYRUN; with no `DATABASE`, direct DRYRUN/APPLY/SAVE modes use
  the installed active database as their selected source.
- Duplicate names, unknown or ambiguous parents, self-parenting and invalid
  hierarchy are refused.
- A child rule is evaluated after applicable parent recognition conditions.
  A syntactically valid child rule therefore does not necessarily recognise
  every file matching only its own condition.

### `DELETE`, `MOVE` and `RENAME`

- `DELETE` is leaf-only unless `RECURSIVE` is supplied. Recursive deletion
  removes the selected type and all descendants, but cannot remove every
  remaining database entry.
- `MOVE` keeps the selected subtree together. A `PARENT` without a position
  defaults to `LAST`. Existing top-level entries may be reordered, but moving
  a nested subtree to a new root is not exposed. Cycles and references inside
  the moved subtree or outside the destination parent's siblings are refused.
- `RENAME` rejects empty, non-printable, overlength, path-separator and
  case-insensitive duplicate names. Case-only spelling changes are supported.
- Hierarchy edits do not rename, remove or change associated `.info` files.
  Renaming or moving a type may therefore change which inherited icon or
  Default Tool resolves for it.

## Inspection and health checks

### `CHECK` and `CHECK ALL`

`CHECK` uses one selected database. It accepts optional `TYPE` and `DATABASE`;
the detailed form is `CHECK VERBOSE`.

`CHECK ALL` reads active and persistent installed databases independently. It
does not fall back silently when one is invalid or unavailable. Comparison
classes are byte-identical, semantically equivalent, semantically divergent and
not comparable. Harmless historical terminal padding is excluded from semantic
comparison, while ordered type records, hierarchy and recognition operands are
compared.

The health check includes:

- database structure and recognition hierarchy;
- dedicated and effective inherited default icons;
- actual active-scope overrides and session-only dedicated icons;
- DiskObject structure, malformed or duplicate application ToolTypes and
  accessible, missing, unset or unverified Default Tools;
- NewIcons graphical metadata, without printing its graphical payload; and
- recognised `DBK`/`DIC` recovery files, stage/held files and transaction
  directories that may indicate incomplete work.

Absolute and assign-based Default Tool paths are probed read-only. Bare command
names and relative names cannot be resolved safely without full Shell
command-path context, so they are normally reported as **unverified**, not as
missing. An inaccessible absolute or assign-based location is also unverified
when its existence cannot be established.

Associated default icons are resolved through their logical `ENV:Sys` and
`ENVARC:Sys` paths. Physical volume names are display information only, so a
renamed boot volume does not affect icon validation. If an existing icon cannot
be loaded by `icon.library`, it is reported as corrupt; if the location cannot
be inspected before loading, the result is unverified and is not counted as
corruption.

`QUIET` suppresses non-actionable detail but retains actionable findings and
the summary. `CHECK ALL` does not inventory dedicated `ENV:` cache residency,
deliberately materialise lazy archive entries, detect unassociated or orphaned
icons, scan unrelated Workbench defaults, perform comprehensive static rule
reachability analysis, repair configuration or clean recovery artifacts.
Those exclusions are intentional for version 1.0.

## Backup and restoration

### Recognition databases

`BACKUP` copies the validated database bytes to a new file. It refuses a
destination that aliases a source or resolves to protected active, persistent,
archive or system storage. `RESTORE` validates the backup and intentionally
replaces the destination set selected by its mode.

Database transactions are staged, verified and rolled back where possible.
Successful transactions remove their temporary files. Failed rollback can
retain `DBK...-recovery.prefs`, `DBK...-held.prefs` or stage evidence with
explicit diagnostics. These files must not be deleted until the recovery
decision is understood.

### Default icons

`BACKUPICON` resolves:

- `SCOPE=ACTIVE`: the active effective icon;
- `SCOPE=PERSISTENT`: the persistent effective icon; or
- `SCOPE=EFFECTIVE` (default): active when usable, with persistent selected
  for a persistent dedicated icon and as the fallback when no active icon can
  be resolved.

The backup contains the exact source `.info` bytes. If an icon is inherited,
the report identifies the actual parent or fallback source; the inherited icon
is not claimed as a dedicated icon belonging to the child.

`RESTOREICON` validates a DiskObject and installs the complete backup bytes
without reconstructing it as a `SETICON` operation. It therefore restores
classic artwork, selected/unselected imagery, ToolTypes, graphical metadata,
Default Tool, icon type, stack/position information and other stored DiskObject
content together. `SETICON`, by contrast, intentionally combines supplied
artwork with operation-specific metadata policies.

## Icon metadata policies

- `CLONEICON` copies the source icon bytes for a dedicated target and preserves
  inherited artwork and metadata exactly.
- `SETICON` takes icon type, classic selected/unselected artwork and icon
  structure from the supplied `ICON`. Its default policy preserves the
  destination scope's effective Default Tool and its application ToolTypes.
  Graphical/NewIcons entries, including protected `IM1` through `IM8` data,
  come from the supplied icon.
- There is no `PRESERVETOOL` switch: preserving the effective Default Tool and
  application ToolTypes is the default `SETICON` policy. `USESOURCE` discards
  that merge policy and uses the supplied icon's complete metadata set
  instead.
- During `SAVE`, persistent metadata is based on persistent effective state and
  active metadata can be based on existing active dedicated state. Thus an
  unrelated temporary `APPLY` ToolType is not implicitly copied into
  persistent storage.
- `SETTOOL` changes only the Default Tool and preserves all other icon
  content. `CLEAR` explicitly removes the Default Tool.
- `SETTOOLTYPE` and `DELETETOOLTYPE` preserve unrelated entries, ordering and
  metadata. They operate on the one icon's decoded application ToolTypes and do
  not expose graphical `IM1` through `IM8` entries.
- `RESTOREICON` restores the complete backup, while `DELETEICON` removes only
  the selected dedicated `.info` file.

### ToolType actions

Keys are case-insensitively matched and must be non-empty printable ASCII.
They may not contain whitespace, `=`, `(` or `)`. Keys are limited to 127
characters and protected `IM1` through `IM8` names are refused. Values are
limited to 1023 characters; quote values containing spaces or equals signs.

- `VALUE=<value>` adds `KEY=<value>` or replaces the matching entry.
- `FLAG` adds `KEY` or replaces the matching entry with a standalone flag.
- `ENABLE` removes disabled `(KEY=...)` / `(KEY)` notation.
- `DISABLE` wraps an existing entry as a disabled ToolType.
- `DELETETOOLTYPE` removes an enabled or disabled matching entry. A missing key
  is a no-op.
- Multiple case-insensitively identical keys are refused as ambiguous.
  `ENABLE` and `DISABLE` also require an existing key. Unrelated malformed
  application entries can cause a mutation to be refused.
- Changing an existing ToolType and authorising replacement of an existing
  dedicated icon are separate concerns: when a dedicated target already
  exists, `REPLACE` is still required by the icon mutation command.

## Runtime activation and safety

Representative native SAVE, APPLY, restore and recognition tests established
immediate activation for the tested recognition changes, with SAVE results
surviving reboot. The implementation itself does not call a verified general
DefIcons reload interface, so this observation is not a guarantee for every
installation. Restart DefIcons or reboot when a local installation requires
it. A successful preference write is not, by itself, proof of runtime reload.

Lazy `ENV:` and external-link behaviour can materialise or expose an active
physical cache during ordinary reads or icon resolution. Read-only diagnostics
do not intentionally populate the full archive, inventory cache residency or
modify DefIcons data.

Transactions use protected-path checks, source/destination identity checks,
staging, verification and rollback. Recoverable failure paths have been
tested, but the implementation does not promise sudden-power-loss atomicity.
Committed updates with non-critical cleanup failure return warning RC 5 and
identify retained artifacts where applicable.

## Practical examples

The paths and recognition types below are illustrative. They are not
guaranteed to exist in a user's installation. Prepare the named files and
types, or substitute suitable disposable values, before running an example.

Read-only inspection and backup planning:

```text
DefIconsCLI CHECK ALL QUIET
DefIconsCLI CHECK ALL VERBOSE
DefIconsCLI CHECK TYPE=flac
DefIconsCLI INFO TYPE=flac
DefIconsCLI TEST RAM:samples/example.flac EXPECT flac
DefIconsCLI BACKUP FILE=RAM:DefIcons-before.prefs
DefIconsCLI BACKUPICON TYPE=flac FILE=RAM:def_flac-backup.info
```

Portable INI operations:

```text
DefIconsCLI EXPORT INI >RAM:DefIcons.ini
DefIconsCLI EXPORT INI TYPE=flac >RAM:flac.ini
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:flac.ini BEFORE=wav APPLY
DefIconsCLI IMPORT INI FILE=RAM:complete-database.ini REPLACE SAVE
```

Offline hierarchy reconstruction:

```text
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:original.prefs OUTPUT=RAM:new.prefs
DefIconsCLI DELETE TYPE=sound RECURSIVE DATABASE=RAM:original.prefs OUTPUT=RAM:no-sound.prefs
DefIconsCLI MOVE TYPE=flac PARENT=music DATABASE=RAM:original.prefs OUTPUT=RAM:moved.prefs
DefIconsCLI RENAME TYPE=flac NEWNAME=flacaudio DATABASE=RAM:original.prefs OUTPUT=RAM:renamed.prefs
```

Installed database maintenance:

```text
DefIconsCLI RESTORE FILE=RAM:DefIcons-before.prefs DRYRUN
DefIconsCLI RESTORE FILE=RAM:DefIcons-before.prefs APPLY
DefIconsCLI RESTORE FILE=RAM:DefIcons-before.prefs SAVE
DefIconsCLI RESTORE FILE=RAM:DefIcons-before.prefs DATABASE=RAM:independent.prefs DRYRUN
```

Icon previews and updates (use a disposable type or established backup first):

```text
DefIconsCLI CLONEICON TYPE=flac DRYRUN
DefIconsCLI SETICON TYPE=flac ICON=Work:Icons/TestFlac.info DRYRUN
DefIconsCLI SETICON TYPE=flac ICON=Work:Icons/TestFlac.info SAVE REPLACE
DefIconsCLI SETTOOL TYPE=flac TOOL=RAM:Programs/MyPlayer DRYRUN
DefIconsCLI SETTOOL TYPE=flac CLEAR SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=flac KEY=PLAYER VALUE="A = B C" DRYRUN
DefIconsCLI SETTOOLTYPE TYPE=flac KEY=AUTOPLAY FLAG SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=flac KEY=AUTOPLAY DISABLE SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=flac KEY=AUTOPLAY ENABLE SAVE REPLACE
DefIconsCLI DELETETOOLTYPE TYPE=flac KEY=AUTOPLAY SAVE REPLACE
DefIconsCLI DELETEICON TYPE=flac DRYRUN
DefIconsCLI RESTOREICON TYPE=flac FILE=RAM:def_flac-backup.info SAVE REPLACE
```

Examples that use `APPLY` change active state only. `SAVE` intentionally
changes persistent state and synchronises active state. Database and icon
`REPLACE` examples are mutating and should be preceded by an appropriate
backup.

## Return codes

| RC | Meaning |
|---:|---|
| `0` | Successful operation, successful preview, successful validation or a complete no-op. |
| `5` | Warning-level result: CHECK findings, a valid empty database, a TEST expectation mismatch or incomplete icon association, or a committed update with a non-critical cleanup/reporting issue. A no-op is normally success; it is not automatically warning. |
| `10` | Invalid arguments, unsupported Workbench without `UNSAFE`, parse/data/path/I/O/output/resolution/mutation/verification error, CHECK errors found in the checked configuration, failed transaction or incomplete rollback. Failure to open icon.library is RC 10. |
| `20` | Allocation failure or an unsupported `TEST` V47 provider/API condition. |

For scripts, distinguish successful execution of `CHECK ALL` from a clean
health result. The command can complete its inspection correctly and still
return RC 10 because it found configuration errors such as an invalid database,
corrupt associated icon or malformed ToolType. RC 5 similarly represents
warning/unverified findings; it does not mean that the health-check command
failed to run. The report's summary and individual findings provide the
distinction.

`EXPORT INI` emits only generated INI data to its normal DOS output, so
redirection such as `>RAM:DefIcons.ini` does not capture diagnostic headings.
`LIST FLAT` similarly emits one type name per line for scripted consumers.

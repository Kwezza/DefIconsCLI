# DefIconsCLI Command List

This document describes the commands implemented by the production
`DefIconsCLI` executable. The authoritative command dispatch and argument
template are in `src/main.c` and `src/deficons_workbench.h`.

## General behavior

- Command and type names are case-insensitive.
- Paths containing spaces should be quoted.
- Unless `DATABASE=<path>` is supplied, database-reading commands search for
  `ENV:DefIcons.prefs`, then `ENVARC:deficons.prefs`, and finally
  `SYS:Prefs/Env-Archive/deficons.prefs`.
- `IMPORT INI` handles both one `Scope=Type` definition and complete
  `Scope=Database` documents. A complete database requires `REPLACE` and
  cannot be combined with positioning switches. Without positioning switches,
  an individual imported type is inserted as the last child of its INI parent.
- `TEST` is different: it always uses the active DefIcons database and native
  identification provider.
- `UNSAFE` can be added to every command below except `TEST`. It overrides only
  the Workbench V47 compatibility floor for that invocation; it does not
  disable path, argument, validation, overwrite, or rollback protections.
- `DRYRUN`, `APPLY`, and `SAVE` are mutually exclusive. IMPORT/DELETE add
  create-only `OUTPUT` as the fourth exclusive destination mode. If no
  destination mode is supplied to an icon-management or database-edit command,
  the command uses `DRYRUN`.

## Command summary

| Command | Syntax | What it does |
|---|---|---|
| `LIST` | `DefIconsCLI LIST [DATABASE=<path>]` | Displays the selected database as an indented type hierarchy. |
| `LIST FLAT` | `DefIconsCLI LIST FLAT [DATABASE=<path>]` | Prints one type name per line, without the report header or hierarchy details. |
| `LIST VERBOSE` | `DefIconsCLI LIST VERBOSE [DATABASE=<path>]` | Displays the hierarchy and includes each type's parent, generation, and whether it has children. |
| `LIST ICONS` | `DefIconsCLI LIST ICONS [DATABASE=<path>]` | Inspects the filesystem-derived persistent default-icon resolution for every type. |
| `LIST INHERITED` | `DefIconsCLI LIST INHERITED [DATABASE=<path>]` | Lists types without a verified dedicated persistent icon and shows where their inherited icons resolve. |
| `INFO` | `DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]` | Reports one type's hierarchy position and independently resolves its active and persistent icons, icon types, Default Tools, application ToolTypes, duplicate-key summary and paths; NewIcons graphical payloads are omitted. |
| `CHECK` | `DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` | Runs read-only checks of database structure and editor compatibility, persistent icons, inheritance, DiskObjects, ToolTypes, and Default Tools. `TYPE` limits the check to one type; `VERBOSE` adds detail. |
| `CHECK ALL` | `DefIconsCLI CHECK ALL [VERBOSE\|QUIET]` | Independently validates the active and persistent recognition databases, compares their bytes and semantic records, checks associated icons/Default Tools in both scopes, and reports documented `DBK`/`DIC` recovery artifacts. Valid divergence is informational; `QUIET` retains actionable findings and the summary. It diagnoses DefIcons configuration only and never repairs, cleans up, or scans unrelated/orphaned defaults. |
| `EXPORT INI` | `DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]` | Writes deterministic DefIcons INI version 1 to standard output. With no `TYPE`, it exports the complete ordered database; with `TYPE`, it exports one portable type definition. |
| `IMPORT INI` | `DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<path>] [REPLACE\|FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Imports a portable `Scope=Type` definition, or replaces the complete database from an explicitly authorised `Scope=Database` document. Full replacement requires `REPLACE` and rejects positioning. The omitted destination mode is DRYRUN. |
| `DELETE` | `DefIconsCLI DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Removes one existing leaf, or with `RECURSIVE` an entire existing subtree. It does not delete associated icons. |
| `MOVE` | `DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>] [FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Repositions or reparents an existing type and its complete subtree. `PARENT` defaults positioning to `LAST`. At least `PARENT` or a position is required. |
| `RENAME` | `DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Renames one existing recognition type without changing its rules, position, parent, or descendants. It does not rename associated icons. |
| `BACKUP` | `DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]` | Validates and copies a DefIcons database to a new verified recovery file. The destination must not be protected active/persistent storage or the installed SYS archive database. |
| `RESTORE` | `DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN\|APPLY\|SAVE]` | Validates a backup and optionally creates or transactionally replaces the selected destination. DRYRUN changes nothing; APPLY targets active storage; SAVE targets persistent and active storage. An omitted mode preserves the legacy installed restore. An explicit DATABASE selects one independent destination. This command does not prove that a running DefIcons provider has reloaded the restored data. |
| `TEST` | `DefIconsCLI TEST <filename> [EXPECT <type>]` | Identifies a file through the active native DefIcons hook, then reports the identified type and its effective active and persistent icon metadata. `EXPECT` makes a different identified type a warning. `DATABASE` and `UNSAFE` are not accepted. |
| `CLONEICON` | `DefIconsCLI CLONEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Finds the nearest usable inherited icon, or the supported generic fallback, and creates a byte-identical dedicated `.info` file. It never overwrites an existing target. |
| `SETICON` | `DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN\|APPLY\|SAVE] [REPLACE] [USESOURCE]` | Installs supplied artwork and graphical metadata. By default it preserves each target scope's effective Default Tool and application ToolTypes. `USESOURCE` uses the supplied icon's complete metadata set. `REPLACE` permits replacement of an existing target. |
| `SETTOOL` | `DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>\|CLEAR} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Changes or explicitly clears the Default Tool of a dedicated icon, creating one from the effective source icon when necessary. `TOOL` and `CLEAR` are mutually exclusive; `REPLACE` permits target replacement. |
| `DELETEICON` | `DefIconsCLI DELETEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Removes only the selected type's dedicated icon. APPLY is refused when a persistent dedicated icon exists because it may be reloaded on demand. SAVE removes persistent and active copies transactionally. |
| `BACKUPICON` | `DefIconsCLI BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE\|PERSISTENT\|EFFECTIVE] [REPLACE]` | Copies the selected resolved `.info` file byte-for-byte to a verified new backup. EFFECTIVE is the default and reports the actual dedicated or inherited source. |
| `RESTOREICON` | `DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Restores the complete backed-up icon bytes, including artwork and all DiskObject metadata. APPLY changes active storage; SAVE changes persistent and active storage. |
| `SETTOOLTYPE` | `DefIconsCLI SETTOOLTYPE TYPE=<name> KEY=<key> {VALUE=<value>\|FLAG\|ENABLE\|DISABLE} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Adds, changes, enables or disables one application ToolType. Matching is by exact case-insensitive key; unrelated ordering, spelling and metadata are preserved. |
| `DELETETOOLTYPE` | `DefIconsCLI DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Removes one enabled or disabled application ToolType. Missing entries are no-ops; duplicate keys and protected graphical metadata are refused. |

## Modes and option meanings

### `DRYRUN`

Validates the operation and reports what would change without modifying
installed preferences or icon files. For IMPORT and DELETE, it serializes and
revalidates the proposed database, then reports its type count and intended
destinations. With no `DATABASE`, this preview uses `ENV:DefIcons.prefs` as the
source and describes the corresponding APPLY and SAVE destinations. With an
explicit `DATABASE`, it is an offline preview of that file; installed databases
are not targeted.

### `APPLY`

For icon commands, changes only `ENV:Sys`. For IMPORT and DELETE, changes only
`ENV:DefIcons.prefs`. The source is the current active `ENV:DefIcons.prefs`;
`DATABASE` cannot be combined with `APPLY`. The change may be lost after a
restart.

### `SAVE`

For icon commands, updates `ENVARC:Sys` and synchronises `ENV:Sys`. For IMPORT
and DELETE, updates `ENVARC:DefIcons.prefs` and synchronises
`ENV:DefIcons.prefs`. Direct database edits use a persistent-first transaction;
if the two paths resolve to the same physical database, it is updated only
once. The source is the current active `ENV:DefIcons.prefs`; `DATABASE` cannot
be combined with `SAVE`. A SAVE database operation reports prior
active/persistent differences because session-only recognition changes are
included.

### `IMPORT` positioning

- `FIRST` inserts the new type as the first child of its parent.
- `LAST` inserts it as the last child of its parent.
- `BEFORE=<type>` inserts it immediately before the named sibling.
- `AFTER=<type>` inserts it immediately after that sibling's subtree.
- `REPLACE` replaces only the named existing type's recognition record. It
  preserves the stored spelling, hierarchy position, and descendants.

The positioning options are mutually exclusive and cannot be combined with
`REPLACE`. The reference for `BEFORE` or `AFTER` must be an immediate sibling
of the imported type. `FIRST` and `LAST` never accept a value. A duplicate type
cannot be inserted, the parent must exist and be unambiguous, and a type cannot
be its own parent.

`REPLACE` does not change the type's stored spelling, parent, hierarchy
position, children, or descendants.

### Complete database import

`Scope=Database` INI files contain all type names, parent relationships,
ordered indexes and ordered recognition rules. They always replace the complete
database and therefore require `REPLACE`; omitting it or combining it with
FIRST/LAST/BEFORE/AFTER is refused before any write. OUTPUT, DRYRUN, APPLY and
SAVE retain their normal database meanings. A reconstruction is parsed and
validated as one complete database before transaction staging.

## Hierarchy editing

`DELETE` remains leaf-only unless `RECURSIVE` is explicitly supplied. Recursive
deletion removes the selected type and every descendant in one database
mutation; unrelated records and ordering are preserved. Deleting a subtree that
contains every remaining entry is rejected.

`MOVE` keeps the selected type's complete subtree together. `FIRST` and `LAST`
refer to child positions under the current or proposed parent. `BEFORE` and
`AFTER` references must be immediate siblings of the destination parent.
`AFTER` places the subtree after the reference type's complete subtree. A
`PARENT` without an explicit position uses `LAST`. Existing top-level entries
can be reordered. Promotion of a nested subtree to top level is not exposed:
although the parser can represent several generation-1 records, the native
DefIcons editor does not retain and display the existing root together with
the promoted subtree. Moves into the selected
subtree, or relative to an entry inside it, are rejected.

`RENAME` preserves recognition-rule bytes after the original name and retains
the hierarchy and descendants. Names are matched case-insensitively; an exact
stored-name no-op does not rewrite the database. A case-only spelling change is
supported. Empty, non-printable, overlength, path-separator, and
case-insensitive duplicate names are rejected.

Hierarchy no-ops are reported without rewriting storage when every selected
destination already contains the correct active state. For `SAVE`, an active
MOVE/RENAME no-op is compared separately with persistent storage: divergent
persistent content is synchronized, while identical active/persistent content
causes no transaction. `DRYRUN` validates and
serializes the proposed database but makes no installed change. The normal
database size, editor-compatibility, transaction, verification, and rollback
rules apply to all hierarchy commands.

## Live database examples

These commands operate on the current active database, not on a named offline
copy:

```text
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:flac.ini BEFORE=wav APPLY
DefIconsCLI IMPORT INI FILE=RAM:flac-corrected.ini REPLACE SAVE
DefIconsCLI DELETE TYPE=flac DRYRUN
DefIconsCLI DELETE TYPE=flac APPLY
DefIconsCLI DELETE TYPE=flac SAVE
DefIconsCLI DELETE TYPE=sound RECURSIVE DRYRUN
DefIconsCLI DELETE TYPE=sound RECURSIVE SAVE
DefIconsCLI MOVE TYPE=wav FIRST SAVE
DefIconsCLI MOVE TYPE=flac PARENT=picture LAST SAVE
DefIconsCLI MOVE TYPE=wav AFTER=mp3 SAVE
DefIconsCLI RENAME TYPE=flac NEWNAME=flacaudio SAVE
```

To create an offline variant instead, use an explicitly named create-only
destination:

```text
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:original.prefs OUTPUT=RAM:new.prefs
DefIconsCLI DELETE TYPE=flac DATABASE=RAM:new.prefs OUTPUT=RAM:new-without-flac.prefs
DefIconsCLI DELETE TYPE=sound RECURSIVE DATABASE=RAM:original.prefs OUTPUT=RAM:no-sound.prefs
DefIconsCLI MOVE TYPE=flac PARENT=picture DATABASE=RAM:original.prefs OUTPUT=RAM:moved.prefs
DefIconsCLI RENAME TYPE=flac NEWNAME=flacaudio DATABASE=RAM:original.prefs OUTPUT=RAM:renamed.prefs
```

## Safety and write behavior

- `EXPORT INI`, `LIST`, `INFO`, `CHECK`, and `TEST` are inspection commands.
- `IMPORT INI`, `DELETE`, `MOVE`, and `RENAME` support two distinct editing routes: create-only
  offline `OUTPUT`, and direct installed-database `APPLY`/`SAVE`.
- Offline `OUTPUT` never overwrites or aliases an input and remains protected
  from active and persistent storage, the installed archive database, and
  other protected system paths.
- `APPLY` transactionally updates only the active database. `SAVE` uses a
  persistent-first transaction and synchronises the active database. Both
  verify the installed bytes after the write and roll back committed stages
  on a failed transaction. Omitted output mode means `DRYRUN`.
- `OUTPUT`, `DRYRUN`, `APPLY` and `SAVE` are mutually exclusive. `DATABASE`
  is allowed with `OUTPUT` and `DRYRUN`, but rejected with `APPLY` and `SAVE`.
- `DATABASE=<path>` never selects an in-place live edit target. It selects the
  source for an offline `OUTPUT` operation or an offline `DATABASE ... DRYRUN`
  preview. The selected source remains unchanged. Direct `APPLY` and `SAVE`
  always read and modify the installed active database.
- `DELETE` accepts only leaf entries unless `RECURSIVE` is present, cannot delete the final remaining entry,
  and is case-insensitive for the type-name match. Ambiguous duplicate names
  are rejected.
- `MOVE` and `RENAME` reject ambiguous names. MOVE also rejects cycles and
  references that are not siblings of the destination parent.
- Repeating a completed deletion or selecting a renamed type by its old name
  fails because the active source database no longer contains that old state.
- APPLY refuses to modify active storage when `ENV:DefIcons.prefs` and
  `ENVARC:DefIcons.prefs` resolve to the same physical database.
- Database hierarchy edits never rename, delete, or modify default icon files.
  Moving or renaming can change inherited icon and Default Tool associations;
  old dedicated icons may become unused and new-name icons may become active.
- Successful preference writes are not evidence of runtime activation. No
  verified DefIcons reload interface is used; restart DefIcons or reboot when
  required by the installation.
- `BACKUP` creates a recovery copy only.
- `RESTORE` is the database command intentionally capable of replacing a
  destination.
- `CLONEICON`, `SETICON`, `SETTOOL`, and the new icon metadata commands use
  staged, verified transactions.
  They do not edit icon pixels or generate new artwork.
- `CLONEICON` never overwrites an existing destination.
- `SETICON` and `SETTOOL` require `REPLACE` before replacing an existing
  target.
- `SETICON` and `SETTOOL` require icon.library V44 or newer.
- `SETTOOLTYPE` and `DELETETOOLTYPE` require an exact, non-empty ASCII key.
  NewIcons graphical entries `IM1` through `IM8` are protected from direct
  modification.
- `TEST` requires icon.library V47 and a compatible native identification
  provider.

## Return codes

| Code | Meaning |
|---:|---|
| `0` | Successful operation or successful validation/plan. |
| `5` | Warning-level result, such as CHECK warnings, a valid empty database, an expectation mismatch, an incomplete identification/icon association, or a committed icon/database update with a non-critical cleanup error. |
| `10` | Invalid arguments, unsupported Workbench without `UNSAFE`, parse/data/path/I/O/output/resolution/mutation/verification errors, CHECK errors, or a failed icon/database transaction, including a partial SAVE. |
| `20` | Allocation failure, or an unsupported `TEST` V47 provider/API condition. Failure to open icon.library itself returns `10`. |

Command data is written to the normal DOS output handle. Diagnostics are written
to the separate DOS V47 error handle when available, with a C `stderr` fallback
on older DOS. In particular, `EXPORT INI` keeps its generated data free of
headings and banners.

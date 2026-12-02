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
| `INFO` | `DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]` | Reports one type's hierarchy position and independently resolves its active and persistent icons, icon types, Default Tools, paths, and association differences. |
| `CHECK` | `DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` | Runs read-only checks of database structure and editor compatibility, persistent icons, inheritance, DiskObjects, ToolTypes, and Default Tools. `TYPE` limits the check to one type; `VERBOSE` adds detail. |
| `EXPORT INI` | `DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]` | Writes deterministic DefIcons INI version 1 to standard output. With no `TYPE`, it exports the complete ordered database; with `TYPE`, it exports one portable type definition. |
| `IMPORT INI` | `DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<path>] [REPLACE\|FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Validates one `Scope=Type` definition, then creates an offline database or directly edits installed preferences. The omitted destination mode is DRYRUN. |
| `DELETE` | `DefIconsCLI DELETE TYPE=<name> [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Removes one existing leaf from an offline or installed database. It does not delete the associated icon. |
| `BACKUP` | `DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]` | Validates and copies a DefIcons database to a new verified recovery file. The destination must not be protected active/persistent storage or the installed SYS archive database. |
| `RESTORE` | `DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>]` | Validates a backup and creates or transactionally replaces the selected destination. With no `DATABASE`, the implementation targets the installed database locations. This command does not prove that a running DefIcons provider has reloaded the restored data. |
| `TEST` | `DefIconsCLI TEST <filename> [EXPECT <type>]` | Identifies a file through the active native DefIcons hook, then reports the identified type and its effective active and persistent icon metadata. `EXPECT` makes a different identified type a warning. `DATABASE` and `UNSAFE` are not accepted. |
| `CLONEICON` | `DefIconsCLI CLONEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Finds the nearest usable inherited icon, or the supported generic fallback, and creates a byte-identical dedicated `.info` file. It never overwrites an existing target. |
| `SETICON` | `DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN\|APPLY\|SAVE] [REPLACE] [USESOURCE]` | Installs a supplied DiskObject as the type's dedicated default icon. By default it preserves each target scope's effective Default Tool. `USESOURCE` uses the supplied icon's Default Tool and ToolTypes. `REPLACE` permits replacement of an existing target. |
| `SETTOOL` | `DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>\|CLEAR} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Changes or explicitly clears the Default Tool of a dedicated icon, creating one from the effective source icon when necessary. `TOOL` and `CLEAR` are mutually exclusive; `REPLACE` permits target replacement. |

## Modes and option meanings

### `DRYRUN`

Validates the operation and reports what would change without modifying
installed preferences or icon files. For IMPORT and DELETE, this includes the
generated database type count and intended installed destinations.

### `APPLY`

For icon commands, changes only `ENV:Sys`. For IMPORT and DELETE, changes only
`ENV:DefIcons.prefs`. The change may be lost after a restart.

### `SAVE`

For icon commands, updates `ENVARC:Sys` and synchronises `ENV:Sys`. For IMPORT
and DELETE, updates `ENVARC:DefIcons.prefs` and synchronises
`ENV:DefIcons.prefs`. A SAVE database operation reports prior active/persistent
differences because session-only recognition changes are included.

### `IMPORT` positioning

- `FIRST` inserts the new type as the first child of its parent.
- `LAST` inserts it as the last child of its parent.
- `BEFORE=<type>` inserts it immediately before the named sibling.
- `AFTER=<type>` inserts it immediately after that sibling's subtree.
- `REPLACE` replaces only the named existing type's recognition record. It
  preserves the stored spelling, hierarchy position, and descendants.

The positioning options are mutually exclusive and cannot be combined with
`REPLACE`. A duplicate type cannot be inserted.

## Safety and write behavior

- `EXPORT INI`, `LIST`, `INFO`, `CHECK`, and `TEST` are inspection commands.
- `IMPORT INI` and `DELETE` retain create-only offline `OUTPUT`, which never
  overwrites or aliases an input and remains protected from system paths.
- `APPLY` updates only the active database. `SAVE` uses a persistent-first
  dual-destination transaction and synchronises the active database. Omitted
  output mode means DRYRUN.
- `OUTPUT`, `DRYRUN`, `APPLY` and `SAVE` are mutually exclusive. `DATABASE`
  is allowed for OUTPUT and DRYRUN, but rejected with APPLY and SAVE.
- `DELETE DATABASE=<path>` changes only which database is read as the source;
  it does **not** select a database to modify in place. If `DATABASE` is
  omitted, `DELETE` searches the normal active/persistent/default locations
  and still writes the altered copy to `OUTPUT`. The selected source,
  including `ENV:DefIcons.prefs` when it is selected, remains unchanged.
- Successful preference writes are not evidence of runtime activation. No
  verified DefIcons reload interface is used; restart DefIcons or reboot when
  required by the installation.
- `BACKUP` creates a recovery copy only.
- `RESTORE` is the database command intentionally capable of replacing a
  destination.
- `CLONEICON`, `SETICON`, and `SETTOOL` use staged, verified transactions.
  They do not edit icon pixels or generate new artwork.
- `CLONEICON` never overwrites an existing destination.
- `SETICON` and `SETTOOL` require `REPLACE` before replacing an existing
  target.
- `SETICON` and `SETTOOL` require icon.library V44 or newer.
- `TEST` requires icon.library V47 and a compatible native identification
  provider.

## Return codes

| Code | Meaning |
|---:|---|
| `0` | Successful operation or successful validation/plan. |
| `5` | Warning-level result, such as CHECK warnings, a valid empty database, an expectation mismatch, an incomplete identification/icon association, or a committed icon update with a non-critical cleanup error. |
| `10` | Invalid arguments, unsupported Workbench without `UNSAFE`, parse/data/path/I/O/output/resolution/mutation/verification errors, CHECK errors, or a partial icon SAVE. |
| `20` | Allocation failure, or an unsupported `TEST` V47 provider/API condition. Failure to open icon.library itself returns `10`. |

Command data is written to the normal DOS output handle. Diagnostics are written
to the separate DOS V47 error handle when available, with a C `stderr` fallback
on older DOS. In particular, `EXPORT INI` keeps its generated data free of
headings and banners.

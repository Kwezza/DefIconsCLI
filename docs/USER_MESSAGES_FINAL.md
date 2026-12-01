# DefIconsCLI Final Production Messages

**Application version:** 0.8.0  
**Implementation basis:** Stages 1 and 2  
**Output scope:** human-readable production output

Examples are illustrative unless a section explicitly says otherwise. INI and
JSON data documents and `LIST FLAT` remain protected machine-readable formats
and are not prose reports.

## Complete command help

```text
Usage:
  DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]
  DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>]
  DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]
  DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<prefs-file>] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>] OUTPUT=<prefs-file>
  DefIconsCLI DELETE TYPE=<name> [DATABASE=<source-prefs-file>] OUTPUT=<new-prefs-file>
  DefIconsCLI LIST [FLAT|VERBOSE|ICONS|INHERITED] [DATABASE=<path>]
  DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]
  DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]
  DefIconsCLI TEST <filename> [EXPECT <type>]
  DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
  DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]
  DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>|CLEAR} [DRYRUN|APPLY|SAVE] [REPLACE]
  BACKUP           Back up the selected DefIcons database to a new file
  RESTORE          Restore a verified DefIcons database backup
  EXPORT INI       Export the full database or one portable type as INI
                   TYPE selects one type definition; DATABASE selects the input
  IMPORT INI       Merge one portable type into a separate output database
  DELETE           Remove one leaf type from a separate output database
  LIST             Display the DefIcons type hierarchy
  LIST FLAT        Print one type name per line
  LIST VERBOSE     Include parent, generation and child status
  LIST ICONS       Inspect persistent default icons
  LIST INHERITED   List types without a dedicated persistent default icon
  CHECK            Validate the database, icons, inheritance and Default Tools
  INFO TYPE=<name> Inspect one type; DATABASE selects the hierarchy
  TEST             Identify a file using the active DefIcons recognition system
  CLONEICON        Create a dedicated default icon from an inherited icon; default mode is DRYRUN
  SETICON          Install a supplied default icon; default mode is DRYRUN
  SETTOOL          Set or CLEAR a default icon's Default Tool; default mode is DRYRUN
  UNSAFE           Allow this invocation on Workbench below V47
```

## Main operation reports

### BACKUP

```text
DefIconsCLI 0.8.0 - Database Backup

Source:       <selected database>
Destination:  <backup path>
Types: <count>
Bytes copied: <bytes>
Verification: Passed

Status: Completed successfully
```

### RESTORE

```text
DefIconsCLI 0.8.0 - Database Restore

Source:       <backup path>
Types: <count>
Bytes restored: <bytes>
Verification: Passed

Status: Completed successfully
DefIcons may require a restart to load the restored rules.

Destinations
  <selected path>: Restored and verified
```

### CHECK

```text
DefIconsCLI 0.8.0 - Configuration Check

Database: <path>

DATABASE
  Structure:             Valid
  Recognition types:     <count>
  Type hierarchy:        Valid

ICONS
  Types checked:         <count>
  Direct icons:          <count>
  Inherited types:       <count>
  Generic fallbacks:     <count>
  Missing icons:         <count>
  Invalid icons:         <count>
  Unique icons inspected: <count>

RESULT
  Errors:                <count>
  Warnings:              <count>
  Unverified:            <count>

No files modified.
```

### LIST

```text
DefIconsCLI 0.8.0 - Type Hierarchy
Database: <path>

root (parent: (none), generation: 1, children: yes)
  child (parent: root, generation: 2, children: no)

Total types: <count>
```

### LIST ICONS

```text
DefIconsCLI 0.8.0 - Default Icon Inventory
Database: <path>
Scope: Persistent default icons (ENVARC:Sys)
Basis: Filesystem-derived; not the live Workbench cache
Active icons: Not inspected
Use INFO TYPE=<name> to inspect active icon metadata.

<type> | data=Persistent Own | source=<type> |
  logical=<path> | physical=<path> | Default Tool=<path>
```

The physical and logical fields remain on one record in the actual report.

### LIST INHERITED

```text
DefIconsCLI 0.8.0 - Inherited Default Icons
Database: <path>
Scope: Persistent default icons (ENVARC:Sys)
Basis: Filesystem-derived; not the live Workbench cache
Types without a verified dedicated persistent icon:

<type> | data=Persistent Inherited | source=<ancestor> | ...

Total without verified dedicated persistent icons: <count>
```

### INFO

```text
DefIconsCLI 0.8.0 - Type Information

Database:       <path>
Type:           <name>
Parent:         <parent>
Generation:     <number>
Has children:   Yes

Resolution basis: filesystem-derived; not the live Workbench cache

ACTIVE (ENV:Sys) - Own
  Source type:  <name>
  Logical path: <path>
  Physical path: <path>

PERSISTENT (ENVARC:Sys) - Inherited
  Source type:  <ancestor>
  Logical path: <path>
  Physical path: <path>
```

### TEST

```text
DefIconsCLI 0.8.0 - File Identification Test

File:              <path>
Identification:    Identified
Identified type:   <type>
Parent type:       <parent>
Root category:     <root>
Real .info file:   Yes
Hierarchy source:  <database>

No files modified.
```

`EXPECT <type>` appends expected/identified values and a PASS/FAIL result.

### CLONEICON

#### DRYRUN

```text
DefIconsCLI 0.8.0 - Clone Default Icon

Operation:       CLONEICON
Type:            <type>
Mode:            DRYRUN
Status:          Validation passed

Action:          Would create a dedicated default icon
No icon files changed.
```

#### APPLY

```text
Results
  Active (ENV:):        Created and verified
  Persistent (ENVARC:): Not changed

This active icon may be lost after a restart.
Status: Completed successfully
```

#### SAVE

```text
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:):        Updated and verified

Status: Completed successfully
```

### SETICON and SETTOOL

```text
DefIconsCLI 0.8.0 - Set Default Icon

Operation:         SETICON
Type:              <type>
Mode:              DRYRUN
Status:            Validation passed
Policy:            PRESERVETOOL

Action: Would update the default icon.
No icon files or Default Tools changed.
```

APPLY reports one verified active update. SAVE reports both persistent and
active outcomes only after both are established. DRYRUN and refused operations
do not claim that files were changed.

### IMPORT INI

```text
DefIconsCLI 0.8.0 - Import Type Definition

Source database: <path>
Imported type: <type>
Parent: <parent>
Insertion mode: LAST

Original types: <count>
Resulting types: <count>
Recognition types preserved: <count>
Hierarchy validation: Passed
Position validation: Passed
Output verification: Passed

Results
  Output database: Created and verified
  Selected source database: Unchanged
  Active DefIcons database: Unchanged
  Default icons: Unchanged

Output: <path>
Status: Completed successfully
```

### DELETE

```text
DefIconsCLI 0.8.0 - Delete Type Definition

Source database: <path>
Type deleted: <type>
Children: 0

Results
  Output database: Created and verified
  Selected source database: Unchanged
  Active DefIcons database: Unchanged
  Default icons: Unchanged

Output: <path>
Status: Completed successfully
```

## Common errors and warnings

```text
DefIconsCLI: Error: Cannot open the DefIcons database.
  File: <path>
  DOS error: 205 (Object not found).
```

```text
DefIconsCLI: Error: Cannot import the type definition.
  Type: flac
  Reason: parent type not found.
```

```text
DefIconsCLI: Warning: Cannot inspect the default icon location.
  Path: <path>
  DOS error: <number> (<description>).
```

```text
DefIconsCLI: Warning: UNSAFE compatibility override enabled for this invocation.
Pre-V47 Workbench versions are unsupported and may crash or reset the system.
```

Expected missing files followed by a successful fallback do not normally
produce a warning.

On the tested AmigaOS 3.2 Shell, ordinary `>file` redirection combines command
output and diagnostics. Use the Shell's separate error redirection when a
machine-readable export must remain clean on failure:

```text
DefIconsCLI EXPORT INI TYPE=mp3 >RAM:mp3.ini *>RAM:errors.txt
```

With this form, a pre-export error leaves the data file empty and writes the
diagnostic to the error file. The command's nonzero return code is unchanged.

## Partial and recovery reports

### Partial SAVE

```text
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:):        Update failed

DefIconsCLI: Error: SETICON failed.
  Reason: <recorded reason>.
  DOS error: <number> (<description>).

Status: Partially completed
```

### Successful rollback

```text
Results
  <destination>: Original restored

Status: Failed
Rollback completed.
```

### Incomplete rollback

```text
Results
  <destination>: Recovery required

Status: Failed
Rollback failed.
DefIconsCLI: Warning: Manual recovery is required.
  Destination: <destination>
  Held original: <actual path>
  Recovery copy: <actual path>
Do not delete the recovery files.
```

Only recovery files supported by the recorded state are listed.

## Host INI and JSON utilities

### Validation

```text
DefIconsCLI 0.8.0 - Type Definition Validation
Format: DefIcons INI v1
Type definition: <type>
Parent: <parent>
Recognition rules: <count>
Record bytes: <bytes>
Status: Validation passed
```

JSON validation uses `Format: DefIconsType JSON v1`.

### Merge success

Host merge utilities report the version, type, parent, operation/placement and
resulting type count, ending with `Status: Completed successfully` where
implemented by the utility.

### Host failures

```text
DefIconsCLI: Error: Cannot parse the DefIcons database.
  File: <path>
  Reason: <parser reason>
  Byte: <offset>.
```

```text
DefIconsCLI: Error: Cannot import the type definition.
  File: <INI path>
  Field: <field>
  Reason: <INI reason>
  Line: <line>
  Byte: <offset>.
```

```text
DefIconsCLI: Error: Cannot merge the type definition.
  Type: <type>
  Reason: <merge reason>.
```

## Source references

| Report or family | Source |
|---|---|
| Help and argument validation | `src/main.c`, `src/deficons_import_args.c`, `src/deficons_backup_args.c` |
| CHECK, LIST, INFO, TEST | `src/commands.c` |
| CLONEICON and SET mutations | `src/commands.c`, `src/icon_clone.c`, `src/icon_mutation.c` |
| Native icon resolution | `src/icon_resolver_amiga.c` |
| BACKUP and RESTORE | `src/deficons_backup_amiga.c` |
| IMPORT INI and DELETE | `src/deficons_import_amiga.c` |
| DOS fault formatting | `src/deficons_diagnostics.c` |
| Host INI utilities | `src/deficons_export_ini.c`, `src/deficons_validate_ini.c`, `src/deficons_merge_ini.c` |
| Host JSON utilities | `src/deficons_export_json.c`, `src/deficons_validate_json.c`, `src/deficons_merge_json.c` |

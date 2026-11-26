# DefIconsCLI user messages audit

**Audit date:** 26 November 2026  
**Scope:** source-visible messages in the current production CLI and the
host INI/JSON exporter, validator and merge utilities.

## A. Executive summary

This is a static, source-based audit. It catalogues 43 logical message
templates/families. A family is one complete screen, one multi-line report, or
one closely related diagnostic template whose alternatives are documented
inside the entry. The 43 entries cover the distinct literal formats and branch
alternatives found while inspecting 339 output/API candidate call lines in
`src/`.

Category totals:

| Category | Entries |
|---|---:|
| Success | 7 |
| Error | 20 |
| Warning | 3 |
| Progress | 1 |
| Information | 9 |
| Prompt | 0 |
| Help | 2 |
| Debug | 1 |
| Other | 0 |
| **Total** | **43** |

Thirty-one entries require review (`Minor`, `Review`, or `Important`); one entry is
explicitly unconfirmed. The main
strengths are detailed reports, explicit `ENV:`/`ENVARC:` wording in the newer
features, and useful DOS-error numbers. The main weaknesses are:

1. error handling is inconsistent between commands: some helpers silently
   report only a final nonzero return;
2. terminology mixes `database`, `preferences`, and `backup`;
3. several native failures omit the operation, path, or DOS error;
4. success reports sometimes say "unchanged" more broadly than the scope
   actually protected by that command;
5. C/host utility wording differs from Amiga production wording for the same
   failures; and
6. stdout report failure is occasionally followed by an additional stderr
   diagnostic, but neither message can guarantee that the partially written
   report is coherent.

Examples below are illustrative, not runtime captures, unless explicitly
identified as source output.

## B. Message index

| ID | Category | Message preview | Review |
|---|---|---|---|
| [MSG-001](#msg-001) | Help | `Usage: ...` | Minor |
| [MSG-002](#msg-002) | Error | `DefIconsCLI: invalid command-line arguments` | Minor |
| [MSG-003](#msg-003) | Error | command-specific argument diagnostics | Review |
| [MSG-004](#msg-004) | Error | path/name/position length diagnostics | OK |
| [MSG-005](#msg-005) | Error | `ERROR: unsupported installed Workbench` | OK |
| [MSG-006](#msg-006) | Warning | `WARNING: UNSAFE compatibility override enabled` | Important |
| [MSG-007](#msg-007) | Error | database discovery/read diagnostics | Review |
| [MSG-008](#msg-008) | Error | parse and export diagnostics with detail fields | Review |
| [MSG-009](#msg-009) | Error | unknown/ambiguous type diagnostics | OK |
| [MSG-010](#msg-010) | Error | generic stdout/icon-inspection failures | Review |
| [MSG-011](#msg-011) | Information | `DefIconsCLI … - Configuration Check` | Minor |
| [MSG-012](#msg-012) | Information | CHECK finding records | Review |
| [MSG-013](#msg-013) | Information | native identification report | Review |
| [MSG-014](#msg-014) | Information | LIST / LIST VERBOSE output | OK |
| [MSG-015](#msg-015) | Information | LIST ICONS / LIST INHERITED reports | Review |
| [MSG-016](#msg-016) | Information | INFO resolution report | Minor |
| [MSG-017](#msg-017) | Success | CLONEICON success/partial report | Important |
| [MSG-018](#msg-018) | Error | CLONEICON refusal/failure | Review |
| [MSG-019](#msg-019) | Success | SETICON/SETTOOL report | Important |
| [MSG-020](#msg-020) | Warning | missing Default Tool warning | OK |
| [MSG-021](#msg-021) | Debug | DOS fallback-attempt diagnostic | Minor |
| [MSG-022](#msg-022) | Error | BACKUP destination protection diagnostics | OK |
| [MSG-023](#msg-023) | Error | BACKUP source/read/staging diagnostics | Review |
| [MSG-024](#msg-024) | Success | `Backup completed successfully.` | OK |
| [MSG-025](#msg-025) | Error | RESTORE destination/staging diagnostics | Review |
| [MSG-026](#msg-026) | Error | RESTORE commit/rollback diagnostics | Important |
| [MSG-027](#msg-027) | Success | `Database files restored successfully.` | OK |
| [MSG-028](#msg-028) | Error | IMPORT/DELETE input and output-path diagnostics | Review |
| [MSG-029](#msg-029) | Error | private-output/staging diagnostics | Review |
| [MSG-030](#msg-030) | Warning | compatibility violation details | OK |
| [MSG-031](#msg-031) | Error | IMPORT/DELETE parse and merge diagnostics | Review |
| [MSG-032](#msg-032) | Error | detailed REPLACE/BEFORE/AFTER/delete refusals | OK |
| [MSG-033](#msg-033) | Success | `DefIconsCLI - IMPORT INI` report | Minor |
| [MSG-034](#msg-034) | Success | `DefIconsCLI - DELETE` report | Minor |
| [MSG-035](#msg-035) | Help | INI/JSON host utility usage | OK |
| [MSG-036](#msg-036) | Error | host exporter diagnostics | Review |
| [MSG-037](#msg-037) | Error | host INI merge diagnostics | Review |
| [MSG-038](#msg-038) | Success | host merge success summaries | OK |
| [MSG-039](#msg-039) | Error | host JSON merge diagnostics | Review |
| [MSG-040](#msg-040) | Information | INI/JSON validator reports | Minor |
| [MSG-041](#msg-041) | Information | exported INI document | Minor |
| [MSG-042](#msg-042) | Information | exported JSON document | Minor |
| [MSG-043](#msg-043) | Progress | temporary/work-item progress markers | Unconfirmed |

## C. Detailed message catalogue

### MSG-001

**Category:** Help  
**Exact message:** the complete multi-line `Usage:` block in
[`print_usage`](../src/main.c:35). Its command synopsis and descriptions are
shown in full in the source; it is intentionally not abbreviated here:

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
  DefIconsCLI SETTOOL TYPE=<name> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]
  BACKUP           Copy the selected binary database to an existing-free file
  RESTORE          Restore a validated binary backup into a destination
  EXPORT INI       Export the full database or one portable type as INI
                   TYPE selects one definition; DATABASE selects the input
  IMPORT INI       Merge one portable type into a separate output database
  DELETE           Remove one leaf type from a separate output database
  LIST             Display the DefIcons type hierarchy
  LIST FLAT        Print one type name per line
  LIST VERBOSE     Include parent, generation, and child status
  LIST ICONS       Inspect active and persistent default icons
  LIST INHERITED   List types without a direct active icon
  CHECK            Validate database, icons, inheritance, and tools
  INFO TYPE=<name> Inspect one type; DATABASE selects the hierarchy
  TEST             Identify a file with the active native provider
  CLONEICON        Copy an inherited icon; default mode is DRYRUN
  SETICON          Install a supplied icon; default mode is DRYRUN
  SETTOOL          Set an icon Default Tool; default mode is DRYRUN
  UNSAFE           Allow this invocation on Workbench below V47
```

**Example output:** same text, wrapped by the caller's terminal.  
**Purpose/trigger:** teach command syntax after argument errors or rejected
options.  
**Source:** [`src/main.c`](../src/main.c), `print_usage`, lines 30-63.  
**Output/destination:** `deficons_diagnostic_printf` -> `vfprintf(stderr)`.  
**Operation:** all CLI commands.  
**Observations:** Minor. "existing-free" is nonstandard English and `LIST
INHERITED`'s description says active while implementation resolves
`PERSISTENT`; this is a correctness/clarity mismatch.

### MSG-002

**Category:** Error  
**Exact message:**

```text
DefIconsCLI: invalid command-line arguments\n
DefIconsCLI: unsupported command: %s\n
DefIconsCLI: failed writing Workbench compatibility diagnostic\n
```

**Example output:**

```text
DefIconsCLI: unsupported command: FROB
```

**Purpose/trigger:** `ReadArgs` failure, unknown command, or a failed
compatibility diagnostic write.  
**Source:** [`src/main.c`](../src/main.c), `main`, lines 334, 343 and 357-359.  
**Output/destination:** stderr.  
**Operation:** command dispatch/startup.  
**Observations:** Minor; the first message does not identify which token or
template item was rejected.

### MSG-003

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: EXPECT is only valid with TEST\n
DefIconsCLI: EXPORT requires INI and accepts only TYPE=<name> and DATABASE=<path>\n
DefIconsCLI: IMPORT requires INI\n
DefIconsCLI: IMPORT INI requires FILE=<ini-file>\n
DefIconsCLI: IMPORT INI FILE value is empty\n
DefIconsCLI: IMPORT INI requires OUTPUT=<prefs-file>\n
DefIconsCLI: IMPORT INI OUTPUT value is empty\n
DefIconsCLI: IMPORT INI DATABASE value is empty\n
DefIconsCLI: IMPORT INI arguments must not be repeated\n
DefIconsCLI: IMPORT INI BEFORE requires a type name\n
DefIconsCLI: IMPORT INI AFTER requires a type name\n
DefIconsCLI: IMPORT INI positioning modes are mutually exclusive\n
DefIconsCLI: IMPORT INI FIRST and LAST do not accept values\n
DefIconsCLI: IMPORT INI REPLACE does not accept a value\n
DefIconsCLI: IMPORT INI REPLACE cannot be combined with positioning\n
DefIconsCLI: DELETE requires TYPE=<name>\n
DefIconsCLI: DELETE TYPE value is empty\n
DefIconsCLI: DELETE requires OUTPUT=<prefs-file>\n
DefIconsCLI: DELETE OUTPUT value is empty\n
DefIconsCLI: DELETE DATABASE value is empty\n
DefIconsCLI: DELETE accepts only TYPE, DATABASE, and OUTPUT\n
DefIconsCLI: DELETE arguments must not be repeated\n
DefIconsCLI: BACKUP and RESTORE require FILE=<backup-file>\n
DefIconsCLI: FILE=<backup-file> must not be empty\n
DefIconsCLI: DATABASE=<path> must not be empty\n
DefIconsCLI: BACKUP and RESTORE accept only FILE=<backup-file> and DATABASE=<path>\n
DefIconsCLI: duplicate FILE or DATABASE argument\n
DefIconsCLI: BACKUP requires FILE=<backup-file> and accepts only DATABASE=<path>\n
DefIconsCLI: RESTORE requires FILE=<backup-file> and accepts only DATABASE=<path>\n
DefIconsCLI: Error: DATABASE cannot be used with TEST.\nTEST operates exclusively on the active DefIcons database.\n
DefIconsCLI: TEST requires <filename> and optionally EXPECT <type>\n
DefIconsCLI: INFO requires TYPE=<name> and optionally DATABASE=<path>\n
DefIconsCLI: CHECK accepts only VERBOSE, TYPE=<name>, and DATABASE=<path>\n
DefIconsCLI: CLONEICON requires TYPE=<name> and at most one mode\n
DefIconsCLI: %s requires TYPE and its matching ICON/TOOL argument, with at most one mode\n
DefIconsCLI: LIST accepts only one display mode and DATABASE=<path>\n
DefIconsCLI: unsupported LIST mode: %s\n
```

**Example output:** `DefIconsCLI: IMPORT INI requires FILE=<ini-file>`.  
**Purpose/trigger:** option/keyword validation before database access.  
**Source:** [`src/main.c`](../src/main.c), `main`, lines 387-798;
[`src/deficons_import_args.c`](../src/deficons_import_args.c), lines
245-276 and 327-343; [`src/deficons_backup_args.c`](../src/deficons_backup_args.c),
lines 127-139.  
**Output/destination:** stderr, usually followed by MSG-001.  
**Operation:** argument parsing for all commands.  
**Observations:** Review. Capitalisation and punctuation are mostly consistent,
but "Error:" is repeated after the `DefIconsCLI:` prefix in only one path.

### MSG-004

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: %s path exceeds %u characters\n
DefIconsCLI: TYPE name exceeds %u characters\n
DefIconsCLI: EXPECT type exceeds %u characters\n
DefIconsCLI: position reference exceeds %u characters\n
```

`%s` is one of `ICON`, `TOOL`, `DATABASE`, `FILE`, or `OUTPUT`; `file path` is
also used by the TEST branch.  
**Example output:** `DefIconsCLI: DATABASE path exceeds 511 characters`.  
**Purpose/trigger:** copied ReadArgs values would overflow fixed buffers.  
**Source:** [`src/main.c`](../src/main.c), `main`, lines 578-854.  
**Output/destination:** stderr.  
**Operation:** all commands accepting names/paths.  
**Observations:** None identified.

### MSG-005

**Category:** Error  
**Exact message:**

```text
DefIconsCLI: ERROR: unsupported installed Workbench; V%lu or later is required.\n
workbench.library V%u.%u; Exec V%u.%u; DOS V%u.%u\n
DefIconsCLI: no database or application operation was attempted.\n
```

If the library cannot be opened:

```text
workbench.library is unavailable; Exec V%u.%u; DOS V%u.%u\n
```

**Purpose/trigger:** Workbench protection rejects an invocation below V47.  
**Source:** [`src/deficons_workbench.c`](../src/deficons_workbench.c),
`deficons_workbench_print_diagnostic`, lines 72-104.  
**Output/destination:** stderr.  
**Operation:** startup for all accepted commands.  
**Observations:** None identified.

### MSG-006

**Category:** Warning  
**Exact message:**

```text
DefIconsCLI: WARNING: UNSAFE compatibility override enabled.\n
DefIconsCLI: WARNING: the installed Workbench is below the supported V%lu minimum.\n
...
DefIconsCLI: WARNING: continuing may crash or reset the Amiga; this override applies only to this invocation.\n
```

The ellipsis is a detected-version line described in MSG-005, not literal
output.  
**Example output:** V47 requirement with Exec/DOS versions.  
**Purpose/trigger:** valid `UNSAFE` override on an unsupported Workbench.  
**Source:** [`src/deficons_workbench.c`](../src/deficons_workbench.c), lines
106-118.  
**Output/destination:** stderr.  
**Operation:** supported mutating/read-only commands started with UNSAFE.  
**Observations:** Important. The warning is explicit, but `UNSAFE` is also
accepted for read-only commands and the danger statement is consequently
broader than the selected command may require.

### MSG-007

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: active DefIcons database ENV:DefIcons.prefs is unavailable (DOS error %ld); hierarchy information omitted\n
DefIconsCLI: cannot open DefIcons database %s (DOS error %ld)\n
DefIconsCLI: no DefIcons database found in ENV:, ENVARC:, or %s\n
DefIconsCLI: cannot open DefIcons database in ENV:, ENVARC:, or %s (DOS error %ld)\n
DefIconsCLI: insufficient memory to read database\n
DefIconsCLI: database exceeds the %lu-byte limit\n
DefIconsCLI: read failed for %s (DOS error %ld)\n
DefIconsCLI: active database unavailable; using saved snapshot %s\n
```

**Example output:** `DefIconsCLI: no DefIcons database found in ENV:, ENVARC:, or SYS:Prefs/Env-Archive/deficons.prefs`.  
**Purpose/trigger:** database search, explicit open, allocation, size and read
failures; fallback selection is informational even within this error-oriented
family.  
**Source:** [`src/main.c`](../src/main.c), `read_database` and `main`, lines
226 and 920-984.  
**Output/destination:** stderr.  
**Operation:** every database-reading command.  
**Observations:** Review. Active `TEST` explicitly hard-codes
`ENV:DefIcons.prefs`, whereas other modules spell the file as
`ENV:deficons.prefs`; AmigaDOS case-insensitivity normally hides this, but it
is inconsistent in output.

### MSG-008

**Category:** Error  
**Exact templates:**

```text
DefIconsCLI: %s in %s at byte %lu[(detail %lu)]\n
DefIconsCLI: %s at byte %lu[(DOS error %ld)]\n
DefIconsCLI: failed flushing INI output (DOS error %ld)\n
```

Parser values include: `invalid parser argument`, `invalid Amiga hunk header
or framing`, `unsupported DefIcons database format or rule action`,
`truncated DefIcons database`, `malformed DefIcons hierarchy or data`,
`DefIcons database exceeds a supported size limit`, and
`insufficient memory while parsing`. INI exporter values include `invalid INI
argument`, `malformed INI syntax`, `INI input exceeds a supported limit`, `INI
does not match the DefIcons definition schema`, `duplicate INI property`,
`invalid DefIcons recognition definition`, `insufficient memory while
processing INI`, `invalid parsed DefIcons database`, and `INI output write
failure`.  
**Purpose/trigger:** parser, serializer/export, or output-flush failure.  
**Source:** [`src/main.c`](../src/main.c), lines 1013-1100;
[`src/deficons_parser.c`](../src/deficons_parser.c), lines 753-769;
[`src/deficons_ini.c`](../src/deficons_ini.c), lines 1847-1867.  
**Output/destination:** stderr.  
**Operation:** all parsed-database commands, especially `EXPORT INI`.  
**Observations:** Review. Some parser strings are understandable only to
developers, and `detail` is not explained to users.

### MSG-009

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: unknown DefIcons type: %s\n
DefIconsCLI: ambiguous DefIcons type name: %s\n
```

**Example output:** `DefIconsCLI: unknown DefIcons type: mp9`.  
**Purpose/trigger:** exact case-insensitive lookup found zero or multiple
case-colliding definitions.  
**Source:** [`src/main.c`](../src/main.c), lines 1050-1058 and 1113-1127.  
**Output/destination:** stderr.  
**Operation:** EXPORT TYPE, INFO, CHECK TYPE, CLONEICON, SETICON, SETTOOL.  
**Observations:** None identified.

### MSG-010

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: failed writing list to stdout\n
DefIconsCLI: cannot open icon.library\n
DefIconsCLI: insufficient memory to initialize icon inspection\n
DefIconsCLI: failed writing CLONEICON output\n
DefIconsCLI: SETICON/SETTOOL require icon.library version 44 or newer\n
DefIconsCLI: insufficient memory during icon inspection\n
DefIconsCLI: failed writing inspection output\n
DefIconsCLI: one or more icon files could not be inspected reliably\n
```

**Purpose/trigger:** report writes, library access, resolver setup, or
inspection failures.  
**Source:** [`src/main.c`](../src/main.c), lines 1145-1358.  
**Output/destination:** stderr.  
**Operation:** LIST/TEST/INFO/CLONEICON/SETICON/SETTOOL/CHECK.  
**Observations:** Review. The generic final message is useful but omits which
icons failed; detailed CHECK findings cover only the CHECK path.

### MSG-011

**Category:** Information  
**Exact message:**

```text
DefIconsCLI %s - Configuration Check

Database: %s

DATABASE
  Structure:             OK (production parser)
  Recognition types:    %lu
  Hierarchy:             OK (production parser)

ICONS
  Types checked:         %lu
...
RESULT
  Errors:                %lu
  Warnings:              %lu
  Unverified:            %lu

No files modified.
```

All intervening headings/counters come from
[`command_check`](../src/commands.c:61), including Direct icons, Inherited
types, Generic fallbacks, Missing/Invalid icons, Unique icons inspected,
Unique tools checked/found/missing and Unverified tools.  
**Example output:** `Recognition types: 124`, with observed counters.  
**Purpose/trigger:** `CHECK` after database parsing and icon/tool probes.  
**Source:** [`src/commands.c`](../src/commands.c), `command_check`, lines
74-129.  
**Output/destination:** stdout.  
**Operation:** CHECK.  
**Observations:** Minor. "production parser" is implementation-oriented and
may not help an end user.

### MSG-012

**Category:** Information  
**Exact template:**

```text
FINDINGS
  %s TYPE=%s
    Source: %s
    Path: %s
    %s [(DOS error %ld)]
```

`%s` severity is `OK`, `INFO`, `WARNING`, `ERROR`, or `UNVERIFIED`; absent
values are `(none)`.  
**Purpose/trigger:** verbose CHECK, or a non-OK finding in normal CHECK.  
**Source:** [`src/commands.c`](../src/commands.c), `print_check_finding`,
lines 15-55; severity labels in [`src/deficons_check.c`](../src/deficons_check.c:525).  
**Output/destination:** stdout.  
**Operation:** CHECK.  
**Observations:** Review. The fifth placeholder is an unlabeled detail; a
label or bullet would make reports easier to scan.

### MSG-013

**Category:** Information  
**Exact message family:** the multi-line `Native identification test` report
with File, Identification, hook availability, identified/parent/root types,
real `.info` presence and hierarchy source, optional DOS/identification error,
FILE-ASSOCIATED ICON, NATIVE DEFAULT TEMPLATE, `INFERRED TEMPLATE CANDIDATES`,
expected-type PASS/FAIL, and `No files modified.`  

```text
DefIconsCLI %s - Native identification test

File:              %s
Identification:    %s
...
FILE-ASSOCIATED ICON
  Available:     Yes
...
Expected type:   %s
Identified type: %s
Result:          %s

No files modified.
```

Identification values are `OK`, `MISSING FILE`, `NOT A FILE`, `UNSUPPORTED
ICON.LIBRARY`, `UNSUPPORTED IDENTIFICATION PROVIDER`, `OUT OF MEMORY`, or
`IDENTIFICATION FAILED`. Icon kind is `generated/default DiskObject` or `real
icon DiskObject`; Workbench kind values are WBDISK through WBKICK or UNKNOWN.  
**Purpose/trigger:** `TEST <filename>`; unavailable icons add `Available: No
(DOS error …)`.  
**Source:** [`src/commands.c`](../src/commands.c), `command_test` and
helpers, lines 149-406.  
**Output/destination:** stdout, with earlier startup failures on stderr.  
**Operation:** TEST.  
**Observations:** Review. The report carefully distinguishes runtime and
inferred provenance, but is long and uses several all-caps status values.

### MSG-014

**Category:** Information  
**Exact templates:**

```text
DefIconsCLI %s
Source: %s

%s [(parent: %s, generation: %u, children: %s)]

Total types: %lu\n
```

`LIST FLAT` emits only the bare type-name lines and omits header/total.  
**Purpose/trigger:** LIST's tree, flat and verbose modes.  
**Source:** [`src/commands.c`](../src/commands.c), `command_list`, lines
521-580.  
**Output/destination:** stdout.  
**Operation:** LIST.  
**Observations:** None identified.

### MSG-015

**Category:** Information  
**Exact report headers:**

```text
DefIconsCLI %s
Database: %s
Resolution: filesystem-derived; not the live Workbench cache
Inventory: PERSISTENT=ENVARC:Sys; ENV: is not probed
Active metadata can be inspected with INFO TYPE=<name>.
```

and:

```text
DefIconsCLI %s
Database: %s
Scope: PERSISTENT (ENVARC:Sys; filesystem-derived)
Types without a verified direct persistent icon:
```

Each row contains scope, data scope, status `OWN`/`INHERITED`/`FALLBACK`/
`MISSING`/`ERROR`, source, logical path, physical path, Default Tool, and an
optional `dos-error`, then `ACTIVE=NOT INSPECTED` for LIST ICONS. Totals use
`Total types:` or `Total without verified direct persistent icons:`.  
**Purpose/trigger:** LIST ICONS and LIST INHERITED.  
**Source:** [`src/commands.c`](../src/commands.c), lines 470-498 and
584-683.  
**Output/destination:** stdout.  
**Operation:** LIST ICONS / LIST INHERITED.  
**Observations:** Review. Compact rows are dense, and the usage description
for LIST INHERITED incorrectly calls the omitted direct icon "active" (see
MSG-001).

### MSG-016

**Category:** Information  
**Exact report:** `INFO` header with Database, Type, Parent, Generation, Has
children and resolution basis, followed by ACTIVE/PERSISTENT blocks:

```text
%s: %s
  Source: %s
  Logical path: %s
  Physical path: %s
  Physical scope: %s
  [Data source: SYS:Prefs/Env-Archive fallback]
  [Error: DOS error %ld]
  Icon type: %d
  Default Tool: %s
  Scope: ACTIVE/PERSISTENT (%s)
Active/persistent association: %s
```

Association is `SAME`, `DIFFERENT`, or `NOT COMPARABLE`; missing values use
`(none)` or `(not set)`.  
**Purpose/trigger:** INFO for a selected type.  
**Source:** [`src/commands.c`](../src/commands.c), `command_info` and
resolution printers, lines 411-467 and 686-741.  
**Output/destination:** stdout.  
**Operation:** INFO.  
**Observations:** Minor. `Physical scope` plus a second `Scope` line is
repetitive.

### MSG-017

**Category:** Success  
**Exact report family:**

```text
DefIconsCLI %s

Database:        %s
Operation:       CLONEICON
Type:            %s
Mode:            %s
Status:          SUCCESS|REFUSED|PARTIAL|OUT OF MEMORY|ERROR
...
Action:          Would create a dedicated icon
No changes made.
```

Successful non-dry-run action variants are:

```text
Action:          Created for this session only
The active icon may be lost after a restart.

Action:          Saved and activated

Action:          Persistent copy committed; active update did not complete
The archived icon remains in place.

Action:          Active copy committed but the operation did not complete cleanly
```

The report includes source/target states (`NOT PRESENT`, `PRESENT`, `CREATED`,
`ERROR`, `NOT CHECKED`).  
**Purpose/trigger:** CLONEICON in DRYRUN/APPLY/SAVE and partial transaction
states.  
**Source:** [`src/commands.c`](../src/commands.c), `command_cloneicon`, lines
806-904; state strings in [`src/icon_clone.c`](../src/icon_clone.c:548-611).  
**Output/destination:** stdout; refusal reason follows on stderr (MSG-018).  
**Operation:** CLONEICON.  
**Observations:** Important. A `PARTIAL` report is classified as successful
enough for the printer (`COMMAND_SUCCESS`) even though the final command
returns a resolution error; "Saved and activated" is not accompanied by a
restart note because SAVE is persistent.

### MSG-018

**Category:** Error  
**Exact template:**

```text
DefIconsCLI: %s[ (DOS error %ld)].
[Destination: %s
]No changes made.
```

Reason values are: `A dedicated icon already exists`; `No readable ancestor
or generic fallback icon was found`; `The selected source icon could not be
validated`; `A destination path is inaccessible or invalid`; `A source or
destination path aliases another target`; and `The verified file copy
failed`.  
**Purpose/trigger:** refused or failed CLONEICON.  
**Source:** [`src/commands.c`](../src/commands.c), `print_clone_error`,
lines 759-800; [`src/icon_clone.c`](../src/icon_clone.c:580-593).  
**Output/destination:** stderr.  
**Operation:** CLONEICON.  
**Observations:** Review. Some branches claim `No changes made` while another
branch with one target created omits it; this is structurally safe but can be
hard to interpret with the preceding partial report.

### MSG-019

**Category:** Success  
**Exact report:** `DefIconsCLI`, Database, Operation, Type, Mode, Status,
Source icon, Effective source, active/persistent Default Tool, Policy, target
states, optional backup paths and one outcome:

```text
No changes made.
Only the active ENV: icon is changed.
Persistent result is retained; active activation failed.
Restore from the reported backup, or rerun SAVE after fixing the active destination.
Persistent and active results verified.
```

Modes are `DRYRUN`, `APPLY`, `SAVE`; policies are `PRESERVETOOL`, `USESOURCE`,
or `CHANGE DEFAULT TOOL`; statuses are `SUCCESS`, `REFUSED`, `PARTIAL`,
`OUT OF MEMORY`, or `ERROR`.  
**Purpose/trigger:** SETICON or SETTOOL.  
**Source:** [`src/commands.c`](../src/commands.c), `command_icon_mutation`,
lines 909-1006.  
**Output/destination:** stdout.  
**Operation:** SETICON / SETTOOL.  
**Observations:** Important. DRYRUN still prints `Status: SUCCESS`, which can
be mistaken for a committed operation unless the following `No changes made`
line is noticed. The APPLY line is correctly limited to ENV but not repeated
for SETTOOL.

### MSG-020

**Category:** Warning  
**Exact messages:**

```text
DefIconsCLI: warning: Default Tool path does not currently resolve to a file: %s\n
DefIconsCLI: %s failed[: %s][ (DOS error %ld)].
```

`%s` operation is SETICON or SETTOOL.  
**Purpose/trigger:** effective Default Tool is not found, or mutation did not
return SUCCESS.  
**Source:** [`src/commands.c`](../src/commands.c), lines 1008-1025.  
**Output/destination:** stderr.  
**Operation:** SETICON / SETTOOL.  
**Observations:** The warning usefully names the unresolved path. The generic
failure can duplicate detail already present in the stdout report.

### MSG-021

**Category:** Debug  
**Exact message:**

```text
DefIconsCLI: DOS operation=%s path=%s error=%ld fallback-attempted=%s\n
```

**Example output:**

```text
DefIconsCLI: DOS operation=Lock path=ENV:Sys/def_sound.info error=205 fallback-attempted=no
```

**Purpose/trigger:** low-level DOS failures during database fallback, icon
resolution, cloning, NameFromLock, or alias/path inspection. The `yes` value
means a fallback was attempted, not necessarily that it succeeded.  
**Source:** [`src/main.c`](../src/main.c:226);
[`src/icon_resolver_amiga.c`](../src/icon_resolver_amiga.c:25);
[`src/icon_clone_amiga.c`](../src/icon_clone_amiga.c:12).  
**Output/destination:** stderr.  
**Operation:** database search and icon operations.  
**Observations:** Minor. This is developer-oriented text in normal builds and
uses numeric DOS errors without the explanatory DOS fault text.

### MSG-022

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: invalid backup path: %s\n
DefIconsCLI: backup destination is protected: %s\n
DefIconsCLI: backup file already exists: %s\n
DefIconsCLI: backup destination aliases the source database\n
DefIconsCLI: cannot inspect backup destination %s (DOS error %ld)\n
DefIconsCLI: cannot access backup directory %s (DOS error %ld)\n
DefIconsCLI: cannot inspect protected directory %s (DOS error %ld)\n
DefIconsCLI: cannot inspect source alias %s (DOS error %ld)\n
DefIconsCLI: backup destination validation failed\n
```

**Purpose/trigger:** create-only output protection rejects a BACKUP target or
cannot prove it safe.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
`check_backup_destination`, lines 579-640.  
**Output/destination:** stderr.  
**Operation:** BACKUP.  
**Observations:** None identified; protection is more useful than a generic
open error.

### MSG-023

**Category:** Error  
**Exact message family:**

```text
DefIconsCLI: failed closing %s (DOS error %ld)\n
DefIconsCLI: invalid %s: %s at byte %lu [(detail %lu)]\n
DefIconsCLI: insufficient memory to read source database\n
DefIconsCLI: cannot read source database %s (DOS error %ld)\n
DefIconsCLI: cannot open specified database %s (DOS error %ld)\n
DefIconsCLI: cannot create backup staging directory (DOS error %ld)\n
DefIconsCLI: cannot create staged backup (DOS error %ld)\n
DefIconsCLI: failed writing staged backup (DOS error %ld)\n
DefIconsCLI: staged backup failed verification (DOS error %ld)\n
DefIconsCLI: cannot create backup %s (DOS error %ld)\n
DefIconsCLI: completed backup failed verification (DOS error %ld)\n
```

**Purpose/trigger:** BACKUP source acquisition, validation, staging, rename or
verification fails. Invalid input includes the parser-status text.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
lines 113-130, 556-576 and 642-817.  
**Output/destination:** stderr.  
**Operation:** BACKUP.  
**Observations:** Review. A failed `append_component` returns without a
message, so some malformed/oversized path paths are silent from the user
perspective.

### MSG-024

**Category:** Success  
**Exact message:**

```text
Source: %s\n
Backup: %s\n
Types: %lu\n
Bytes copied: %lu\n
Backup verification: PASS\n\n
Backup completed successfully.\n
```

**Purpose/trigger:** verified staged backup was renamed and re-verified.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
`deficons_backup_run`, lines 808-817.  
**Output/destination:** stderr (through diagnostics wrapper, despite being a
success report).  
**Operation:** BACKUP.  
**Observations:** None identified.

### MSG-025

**Category:** Error  
**Exact message family:**

```text
DefIconsCLI: cannot read backup %s (DOS error %ld)\n
DefIconsCLI: restore destination path is too long: %s\n
DefIconsCLI: invalid restore destination: %s\n
DefIconsCLI: cannot access restore directory %s (DOS error %ld)\n
DefIconsCLI: cannot create restore staging directory (DOS error %ld)\n
DefIconsCLI: cannot create staged restore for %s (DOS error %ld)\n
DefIconsCLI: staged restore failed verification for %s (DOS error %ld)\n
DefIconsCLI: cannot preserve destination %s (DOS error %ld)\n
DefIconsCLI: recovery copy failed verification for %s (DOS error %ld)\n
DefIconsCLI: cannot remove recovery directory %s (DOS error %ld)\n
```

**Purpose/trigger:** RESTORE cannot read/validate a backup or prepare both
staged output and recovery copy.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
lines 832-1079 and 1088-1180.  
**Output/destination:** stderr.  
**Operation:** RESTORE.  
**Observations:** Review. A staged-write/flush failure in
`prepare_destination` returns failure without a dedicated diagnostic.

### MSG-026

**Category:** Error  
**Exact message family:**

```text
DefIconsCLI: restore source aliases destination[ %s]\n
DefIconsCLI: cannot preserve existing destination %s (DOS error %ld)\n
DefIconsCLI: cannot install restored destination %s (DOS error %ld)\n
DefIconsCLI: rollback could not remove %s (DOS error %ld)\n
DefIconsCLI: rollback could not restore %s (DOS error %ld)\n
DefIconsCLI: rollback could not remove newly created %s (DOS error %ld)\n
DefIconsCLI: restored destination failed verification %s (DOS error %ld)\n
DefIconsCLI: restore failed; rollback %s\n
DefIconsCLI: recovery files for %s are %s and %s\n
DefIconsCLI: %s did not originally exist; the failed rollback left the new file at %s\n
```

**Example output:** `DefIconsCLI: restore failed; rollback completed`.  
**Purpose/trigger:** alias refusal, commit failure, verification failure, or
rollback status/recovery information.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
lines 980-1245.  
**Output/destination:** stderr.  
**Operation:** RESTORE.  
**Observations:** Important. Rollback diagnostics are appropriate and
actionable, but a failed cleanup can make a theoretically restored state
require manual inspection.

### MSG-027

**Category:** Success  
**Exact message:**

```text
Restore source: %s\n
Types: %lu\n
Bytes restored: %lu\n
Destination verification: PASS\n\n
Database files restored successfully.\n
DefIcons may require a restart to load the restored rules.\n
```

**Purpose/trigger:** all selected destinations were committed and verified.  
**Source:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
lines 1264-1272.  
**Output/destination:** stderr.  
**Operation:** RESTORE.  
**Observations:** None identified; the restart qualification is valuable.

### MSG-028

**Category:** Error  
**Exact message family:**

```text
DefIconsCLI: cannot open %s %s (DOS error %ld)\n
DefIconsCLI: insufficient memory to read %s %s\n
DefIconsCLI: read failed for %s %s (DOS error %ld)\n
DefIconsCLI: %s %s exceeds the %lu-byte limit\n
DefIconsCLI: close failed for %s %s (DOS error %ld)\n
DefIconsCLI: invalid output path: %s\n
DefIconsCLI: output path is protected: %s\n
DefIconsCLI: output file already exists: %s\n
DefIconsCLI: output aliases the source database\n
DefIconsCLI: output aliases the INI definition\n
DefIconsCLI: cannot inspect output %s (DOS error %ld)\n
DefIconsCLI: cannot access output directory %s (DOS error %ld)\n
DefIconsCLI: cannot inspect protected directory %s (DOS error %ld)\n
DefIconsCLI: cannot inspect input alias %s (DOS error %ld)\n
DefIconsCLI: output validation failed\n
```

**Purpose/trigger:** IMPORT/DELETE input read or create-only output protection
fails. `%s` description is `INI definition` or `DefIcons database`.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
lines 30-102 and 186-249.  
**Output/destination:** stderr.  
**Operation:** IMPORT INI / DELETE.  
**Observations:** Review. "cannot open DefIcons database" is emitted for each
missing fallback candidate, followed by the concise not-found result; the
extra volume may look like repeated failure.

### MSG-029

**Category:** Error  
**Exact messages:**

```text
DefIconsCLI: cannot create private output directory\n
DefIconsCLI: cannot create temporary output (DOS error %ld)\n
DefIconsCLI: failed writing staged preferences (DOS error %ld)\n
DefIconsCLI: failed closing merged preferences (DOS error %ld)\n
DefIconsCLI: temporary preferences failed verification (DOS error %ld)\n
DefIconsCLI: cannot install merged output %s (DOS error %ld)\n
DefIconsCLI: committed preferences failed verification (DOS error %ld)\n
DefIconsCLI: cannot remove temporary directory %s (DOS error %ld)\n
DefIconsCLI: failed removing invalid output %s (DOS error %ld)\n
```

**Purpose/trigger:** private staging/commit/cleanup for generated IMPORT or
DELETE databases.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
`write_output`, lines 424-531.  
**Output/destination:** stderr.  
**Operation:** IMPORT INI / DELETE.  
**Observations:** Review. "cannot create private output directory" omits the
DOS error that was already captured.

### MSG-030

**Category:** Warning  
**Exact message:**

```text
DefIconsCLI: compatibility violation in %s: type '%s', opcode %lu at byte %lu expands to %lu characters (limit %lu)\n
DefIconsCLI: cannot import type '%s': %lu incompatible operand%s\n
DefIconsCLI: cannot edit database %s: %lu incompatible operand%s\n
```

**Purpose/trigger:** imported record or source database contains an operand
above the AmigaOS 3.2 editor's known limit.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
`report_compatibility_violation` and `deficons_import_amiga_run`, lines
533-570 and 675-733.  
**Output/destination:** stderr.  
**Operation:** IMPORT INI.  
**Observations:** None identified; detail and limit are clear.

### MSG-031

**Category:** Error  
**Exact message family:**

```text
DefIconsCLI: invalid INI at %s: %s (line %lu, byte %lu)\n
DefIconsCLI: using database %s\n
DefIconsCLI: invalid DefIcons database %s: %s at byte %lu\n
DefIconsCLI: cannot replace type '%s': %s\n
DefIconsCLI: cannot merge type '%s': %s (escaped characters %lu)\n
DefIconsCLI: cannot size merged database: %s\n
DefIconsCLI: insufficient memory for serialized output\n
DefIconsCLI: merged database serialization failed: %s\n
DefIconsCLI: generated database failed final validation\n
DefIconsCLI: cannot delete type '%s': %s\n
DefIconsCLI: cannot size deleted database: %s\n
DefIconsCLI: deleted database serialization failed: %s\n
```

`%s` merge status alternatives are documented in `deficons_merge_status_message`
and include parent not found/ambiguous, existing type, self-parent, hierarchy
depth/size/type limits, unsafe editor rule, not found/ambiguous, child
definitions, empty-database protection, position-reference errors and
replacement-parent mismatch.  
**Purpose/trigger:** parse, compatibility-independent merge, serialization or
post-serialization validation failures.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
lines 657-844 and 1008-1098; status text in
[`src/deficons_merge.c`](../src/deficons_merge.c:1624-1674).  
**Output/destination:** stderr. `using database` is informational.  
**Operation:** IMPORT INI / DELETE.  
**Observations:** Review. "escaped characters" exposes the merge-detail value
without explaining what it means for every status.

### MSG-032

**Category:** Error  
**Exact messages:**

```text
ERROR: Cannot replace type "%s".

Existing parent: %s
Imported parent: %s

REPLACE cannot change the parent of an existing type.
No output created.

ERROR: Cannot insert "%s" %s "%s".

Imported parent: %s
The reference type must be an immediate sibling.
No output created.

ERROR: Cannot delete type "%s".
The type has child definitions.
Only leaf-entry deletion is supported.
No output created.
```

**Purpose/trigger:** parent-changing REPLACE, non-sibling positioning, or
non-leaf DELETE.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
lines 754-800 and 1039-1056.  
**Output/destination:** stderr. A generic MSG-031 line follows the REPLACE and
INSERT special explanations.  
**Operation:** IMPORT INI / DELETE.  
**Observations:** None identified; the constraints and no-output guarantee are
clear.

### MSG-033

**Category:** Success  
**Exact report:** for REPLACE:

```text
DefIconsCLI - IMPORT INI

Database: %s
Imported type: %s
Operation: REPLACE

Existing type: %s
Existing parent: %s
Previous sibling: %s
Next sibling: %s
Immediate children: %lu
Descendants: %lu

Original types: %lu
Resulting types: %lu

Original recognition record: %lu bytes
Replacement recognition record: %lu bytes
[Recognition definition: unchanged]
Unrelated records preserved: %lu
Hierarchy validation: PASSED
Position validation: PASSED
Output verification: PASSED

Output: %s
Original database unchanged.
Installed preferences unchanged.
Default icons unchanged.
```

For insertion, the report substitutes Parent, Insertion mode, optional
Reference type, Previous/Next sibling, Original/Resulting types, Recognition
records preserved, and `Installed preferences unchanged`.  
**Purpose/trigger:** successful IMPORT INI merge or replacement after final
verification.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
lines 860-959.  
**Output/destination:** AmigaDOS `Output()` via `FPrintf`.  
**Operation:** IMPORT INI.  
**Observations:** Minor. "Original database unchanged" refers to the selected
input, not every database candidate. The separate "installed preferences"
statement correctly scopes installation, but the wording is repetitive.

### MSG-034

**Category:** Success  
**Exact message:**

```text
DefIconsCLI - DELETE

Database: %s
Type: %s
Children: 0

Original types: %lu
Remaining types: %lu
Recognition records preserved: %lu
Hierarchy validation: PASSED
Output verification: PASSED

Output: %s
Original database unchanged.
Installed preferences unchanged.
Default icons unchanged.
```

**Purpose/trigger:** successful leaf DELETE and verification.  
**Source:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
lines 1104-1118.  
**Output/destination:** AmigaDOS stdout via `FPrintf(Output(), ...)`.  
**Operation:** DELETE.  
**Observations:** Minor. `Recognition records preserved` is actually equal to
remaining type count; the label could be clearer.

### MSG-035

**Category:** Help  
**Exact messages:**

```text
Usage: %s INPUT OUTPUT [TYPE=<name>] [--overwrite]\n
Usage: %s INPUT_DATABASE TYPE_INI OUTPUT_DATABASE [--overwrite] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n
Usage: %s INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE [--overwrite] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n
Usage: %s [--show-hex] FILE\n
```

The first usage serves INI and JSON exporters; the last serves both
validators.  
**Purpose/trigger:** wrong host-utility argument count/keywords.  
**Source:** [`src/deficons_export_ini.c`](../src/deficons_export_ini.c:66),
[`src/deficons_export_json.c`](../src/deficons_export_json.c:23),
[`src/deficons_merge_ini.c`](../src/deficons_merge_ini.c:91),
[`src/deficons_merge_json.c`](../src/deficons_merge_json.c:20),
[`src/deficons_validate_ini.c`](../src/deficons_validate_ini.c:77),
[`src/deficons_validate_json.c`](../src/deficons_validate_json.c:8).  
**Output/destination:** stderr.  
**Operation:** host utilities.  
**Observations:** None identified.

### MSG-036

**Category:** Error  
**Exact templates used by host INI/JSON exporters:**

```text
Cannot read/open/determine size of/close/read complete input '%s'.\n
Input '%s' exceeds the supported [size] limit.\n
Insufficient memory while reading '%s'.\n
Refusing to overwrite the input file.\n
Output '%s' already exists[; use --overwrite to replace it].\n
[Unknown|Ambiguous] DefIcons type '%s'.\n
Cannot parse '%s': %s at offset %lu.\n
Cannot open output '%s'.\n
Cannot export [INI] '%s': %s[ at offset %lu].\n
Cannot finish output '%s'.\n
```

**Purpose/trigger:** host exporter input, output-protection, parse, type
lookup, serialization or final write errors.  
**Source:** [`src/deficons_export_ini.c`](../src/deficons_export_ini.c:15-159)
and [`src/deficons_export_json.c`](../src/deficons_export_json.c:99-278).  
**Output/destination:** stderr.  
**Operation:** host INI/JSON export.  
**Observations:** Review. INI silently suppresses the parser error detail;
JSON reports it. INI says "supported limit" while JSON says "supported size
limit".

### MSG-037

**Category:** Error  
**Exact messages:**

```text
REPLACE cannot be combined with positioning.\n
Output '%s' already exists.\n
Output aliases an input.\n
Cannot serialize generated database.\n
Cannot finish output '%s'.\n
Cannot read input '%s'.\n
Input '%s' exceeds its size limit.\n
Cannot read complete input '%s'.\n
```

**Purpose/trigger:** host INI merge rejects options/files or cannot read,
merge, serialize or finish the output. Parse/merge failures are sometimes
silent.  
**Source:** [`src/deficons_merge_ini.c`](../src/deficons_merge_ini.c:18-245).  
**Output/destination:** stderr.  
**Operation:** `deficons_merge_ini` utility.  
**Observations:** Review. Failed database parsing, INI import and merge calls
exit nonzero without displaying the detailed cause.

### MSG-038

**Category:** Success  
**Exact messages:**

```text
%s: %s\n
```

where the first placeholder is `Replaced` or `Inserted`; the JSON utility's
richer report is:

```text
Replaced: %s
Parent: %s
Type count: %lu
[Recognition definition unchanged.]
[Existing type-name spelling retained.]
```

or:

```text
Inserted: %s
Parent: %s
Placement: %s (index %lu)
Type count: %lu
```

**Purpose/trigger:** successful host merge.  
**Source:** [`src/deficons_merge_ini.c`](../src/deficons_merge_ini.c:243);
[`src/deficons_merge_json.c`](../src/deficons_merge_json.c:591-624).  
**Output/destination:** stdout.  
**Operation:** host INI/JSON merge.  
**Observations:** The two utilities have materially different detail levels.

### MSG-039

**Category:** Error  
**Exact message family:**

```text
Cannot open/determine input size/close input/read complete input '%s'.\n
Input '%s' exceeds the supported size limit.\n
Insufficient memory while reading '%s'.\n
Cannot create a temporary output for '%s'.\n
Cannot open temporary output '%s'.\n
Cannot write/flush/commit/close/install output '%s'.\n
Refusing an unsafe output replacement.\n
Compatibility violation in '%s': type '%s', opcode %u at byte %lu has an escaped length of %lu characters (limit %lu).\n
Cannot edit '%s': %lu incompatible operand%s.\n
Cannot import '%s': %lu incompatible operand%s.\n
REPLACE must not be repeated.\n
REPLACE and insertion modes are mutually exclusive.\n
Refusing to overwrite an input file.\n
Refusing to write into ENV: or ENVARC:.\n
Output '%s' already exists; use --overwrite to replace it.\n
Cannot parse '%s': %s at offset %lu.\n
Cannot import '%s': %s at offset %lu (%s).\n
Cannot insert '%s' %s '%s': imported parent '%s'; the reference must be an immediate sibling.\n
Cannot %s '%s': %s (detail %lu).\n
Cannot size merged database: %s.\n
Insufficient memory for merged output.\n
Cannot serialize merged database: %s.\n
```

**Purpose/trigger:** complete host JSON merge and safety/error paths.  
**Source:** [`src/deficons_merge_json.c`](../src/deficons_merge_json.c:135-586).  
**Output/destination:** stderr.  
**Operation:** `deficons_merge_json` utility.  
**Observations:** Review. Wording is generally actionable, but the native and
host compatibility reports use different punctuation and omit/present the
`DefIconsCLI:` prefix differently.

### MSG-040

**Category:** Information  
**Exact messages:**

```text
VALID: DefIcons INI v1\n
VALID: DefIconsType v1\n
Type: %s\n
Parent: %s\n
Actions: %lu\n
Record bytes: %lu\n
<optional uppercase hex>\n

INVALID: %s at line %lu, byte %lu (%s).\n
INVALID: %s at byte %lu (%s).\n
Cannot [open|determine input size for|read complete input|close input] '%s'.\n
```

**Example output:**

```text
VALID: DefIcons INI v1
Type: flac
Parent: sound
Actions: 4
Record bytes: 16
```

**Purpose/trigger:** host INI/JSON validation and optional `--show-hex`.  
**Source:** [`src/deficons_validate_ini.c`](../src/deficons_validate_ini.c:45-105);
[`src/deficons_validate_json.c`](../src/deficons_validate_json.c:69-132).  
**Output/destination:** successful/invalid summaries on stdout/stderr
respectively.  
**Operation:** host validators.  
**Observations:** Minor. Root parents are displayed as `null`; this is a
validator convention and not accepted as an INI `Parent` value.

### MSG-041

**Category:** Information  
**Exact document structure (dynamic values substituted):**

```ini
[DefIcons]
Version=1
Scope=Database
TypeCount=%lu

[Type]
Index=%lu
Name=%s
Parent=%s

[Rules]
Rule1=...
```

Single-type scope instead begins:

```ini
[DefIcons]
Version=1
Scope=Type
```

and omits `Index`. Rule labels emit decoded `END`, `MATCH`, `SEARCH`,
`SEARCHSKIPSPACES`, `FILESIZE`, `NAMEPATTERN`, `PROTECTION`, `OR`, `ISASCII`
or `MACROCLASS`.  
**Purpose/trigger:** successful `EXPORT INI`, native stdout or host output
file. It is data, but all of its text is user-visible and therefore included.  
**Source:** [`src/deficons_ini.c`](../src/deficons_ini.c),
`output_type`, `deficons_ini_export`, and `deficons_ini_export_type`, lines
1698-1841; action labels at lines 1615-1624.  
**Output/destination:** supplied DOS writer/stdout for native EXPORT; a file
for the host exporter.  
**Operation:** EXPORT INI.  
**Observations:** Minor. The full-database form is export-only; that
distinction is in documentation rather than the document banner.

### MSG-042

**Category:** Information  
**Exact document family:** deterministic JSON with:

```json
{
  "schemaVersion": 1,
  "format": "DefIcons",
  "database": {
    "typeCount": %lu,
    "hunkType": "HUNK_DATA",
    "sourceSize": %lu,
    "payloadOffset": %lu,
    "payloadSize": %lu
  },
  "types": [...]
}
```

Single-type output uses `"format": "DefIconsType"` and omits database/source
metadata. Action objects always expose `opcode`, `action` and
`rawOperandsHex`, plus opcode-specific fields.  
**Purpose/trigger:** successful host JSON export. (The current production CLI
only accepts EXPORT INI.)  
**Source:** [`src/deficons_json.c`](../src/deficons_json.c),
`deficons_json_export` and `deficons_json_export_type`, lines 750-848, with
action/type writers at lines 450-750.  
**Output/destination:** file.  
**Operation:** historical host JSON exporter.  
**Observations:** Minor. The JSON schema is significantly more diagnostic than
portable INI and should remain clearly identified as a separate exchange
format.

### MSG-043

**Category:** Progress  
**Exact messages:** no user-facing production progress cadence was found.
Temporary directory/file names such as `DBK%04lx...` and `DIM%04lx...` are
internal and never normally printed. Native progress logging exists only in
test support and `WB31Probe`.  
**Purpose/trigger:** not applicable to production. Included to close the
progress-output audit explicitly.  
**Source:** no production output call; test-only examples occur under
[`tests/native/diagnostics/`](../tests/native/diagnostics/) and
[`WB31Probe.c`](../WB31Probe.c).  
**Output/destination:** test logs / console only.  
**Operation:** test infrastructure, not DefIconsCLI.  
**Observations:** Unconfirmed at runtime. Long native operations provide no
normal progress messages, so a hung or slow copy presents no intermediate
feedback. Test-only progress markers were excluded from production totals.

## D. Potential improvements

| Priority | Message ID | Current issue | Suggested improvement | Reason |
|---|---|---|---|---|
| 1 | MSG-006 | UNSAFE warning is generic for read-only and mutating operations. | Identify the selected operation and exact affected scope. | Users need to understand the actual risk accepted. |
| 1 | MSG-017, MSG-019 | DRYRUN can print `Status: SUCCESS`; partial transactions need careful interpretation. | Add a distinct validation outcome such as `PLAN VALID` for dry runs and `PARTIAL` remains prominent. | Prevents validation from looking like committed success. |
| 1 | MSG-026 | Commit failure can leave recovery state requiring manual action. | Always finish with one explicit state line and list exact next steps/paths. | Improves recovery during the highest-risk failure. |
| 1 | MSG-036, MSG-037 | Some host parse/merge failures return nonzero without a cause. | Print parser/import/merge status and offset/detail on every failure. | Silent failures are not diagnosable. |
| 2 | MSG-001, MSG-015 | LIST INHERITED is described as active in help but implementation is persistent. | Say `PERSISTENT` or `ENVARC:Sys` in help and output. | Removes a direct terminology mismatch. |
| 2 | MSG-007 | Active path casing varies (`DefIcons.prefs` versus `deficons.prefs`). | Use one canonical spelling in source text and reports. | Improves consistency and copy/paste reliability on case-sensitive host tools. |
| 2 | MSG-029, MSG-031 | Several errors omit captured DOS/path/detail information. | Include the operation, path and DOS error wherever available. | Makes native failures actionable. |
| 2 | MSG-021 | Low-level DOS diagnostics expose numeric errors only. | Optionally append `Fault` text after the numeric code. | Better Amiga-user understanding. |
| 2 | MSG-024, MSG-027 | BACKUP/RESTORE success goes to stderr. | Consider stdout for successful reports and reserve stderr for warnings/errors. | Aligns conventions and shell redirection. |
| 3 | MSG-003 | One command-specific error uses `Error:` after the `DefIconsCLI:` prefix. | Use one consistent `DefIconsCLI: message` or severity pattern. | Cosmetic consistency. |
| 3 | MSG-011 | "production parser" is implementation-facing. | Say `valid` or `validated successfully`. | More useful to end users. |
| 3 | MSG-016 | Scope is repeated in adjacent labels. | Consolidate into `ACTIVE (ENV:Sys)` and `PERSISTENT (ENVARC:Sys)` headings. | Shortens dense reports. |
| 3 | MSG-041, MSG-042 | Exported document type/scope conventions are partly explained only in docs. | Add a short, stable schema identifier and document whether the form is importable. | Reduces confusion between data and accepted input. |

## E. Message consistency guidelines

1. **Success/failure:** begin committed-success reports with a direct verb
   (`Created`, `Saved`, `Restored`, `Exported`, `Deleted`). Use
   `Would ...` plus `No changes made` for dry runs. Never use `SUCCESS` for an
   uncommitted plan.
2. **Severity:** use `Error:`, `Warning:` or `Info:` consistently after a
   single `DefIconsCLI:` prefix. Avoid title-only strings such as `ERROR:`
   except where backwards compatibility requires them.
3. **Progress:** for work with multiple files or stages, print bounded,
   meaningful checkpoints (for example, `Preparing`, `Verifying`,
   `Committing`) only once state changes; avoid per-byte chatter.
4. **Paths:** quote paths, preserve the user's spelling, and always pair a
   failed operation with the exact path and DOS error when available.
5. **DOS errors:** display both the operation and numeric code; where
   supported, append a short DOS fault description. Do not expose a bare
   `detail` number without explaining it.
6. **ENV/ENVARC:** say `active ENV:` for session-only state and `persistent
   ENVARC:` for saved state. A command that creates a separate output file
   should say it did not modify installed preferences rather than merely
   claiming an unidentified "database" is unchanged.
7. **Capitalisation:** command and keyword names remain uppercase in syntax;
   prose uses sentence case. Keep labels such as `Database:`, `Output:`, and
   `Type:` in title case.
8. **Punctuation:** terminate complete error/warning sentences with a period;
   leave concise table labels and data rows without terminal punctuation.
9. **Usefulness:** an error should state what failed, the exact affected path,
   why it failed where known, and a safe next action. Transaction failures
   must state the verified final state explicitly.
10. **Density:** retain detailed reports, but put the final state first and
    optional verification counters after it.

## F. Coverage and limitations

### Inspected source

- Production-linked Amiga files in [`src/`](../src/), including all
  `AMIGA_OBJECTS` and their directly called status/format helpers from the
  [`Makefile`](../Makefile).
- Host exporters, validators and merge utilities:
  `deficons_export_ini.c`, `deficons_validate_ini.c`,
  `deficons_merge_ini.c`, `deficons_export_json.c`,
  `deficons_validate_json.c`, and `deficons_merge_json.c`.
- Structured INI/JSON output writers in `deficons_ini.c` and
  `deficons_json.c`.
- Headers and supporting status-name modules used by reported messages.

### Output mechanisms searched

The second pass searched for `printf`, `fprintf`, `vfprintf`, `fputs`,
`puts`, `putchar`, AmigaDOS `FPrintf`, `Write`, `PrintFault`-style APIs,
`deficons_diagnostic_printf`, project report callbacks, and status-message
functions returning text that is later interpolated. `Makefile` linkage was
used to distinguish production code from test helpers.

### Dynamic construction

All discovered placeholders and helper-returned parser/merge/status values
were resolved as families with explicit alternative lists where practical.
Examples are illustrative. Full INI/JSON rule bodies are represented as
schemas rather than every possible database-dependent value; this is an
inventory of message templates, not a dump of all possible recognition data.

### Borderline and excluded material

- `WB31Probe.c`, `tests/`, `tests/native/diagnostics/`, and native test fault
  injection are not part of the production binary. Their test output is
  excluded, except MSG-043 notes their existence.
- Strings that are only internal filenames, INI/JSON field lookups, constant
  assignment names, temporary component names, or `ReadArgs` templates are
  excluded unless displayed to a user.
- Parser field names such as `Rule.MATCH.bytesHex` are included in invalid-INI
  messages when supplied as the dynamic `field` value, rather than receiving
  standalone IDs.
- The JSON source is currently linked by host utilities; it is not accepted by
  the current `DefIconsCLI EXPORT` command. MSG-042 marks that limitation.
- The `$VER:` version string is not directly printed by the program in an
  observed command path and is excluded from the catalogue totals.

### Unconfirmed runtime behaviour

Static inspection cannot establish all terminal/AmigaDOS redirection details,
the exact DOS fault text supplied by Workbench, partial-write visibility after
a stdout failure, or the final console appearance of long reports. Native
runtime validation exists for many main INI flows, but was not used as a
claim that every rare error branch in this audit has executed.

### Completeness cross-check

The final source search found 339 lines containing a user-output or output-API
candidate in `src/`; this count includes `Write` calls that were subsequently
classified as binary data writes rather than messages. Every production output
route found by that pass terminates in one of:

1. a catalogued direct format family;
2. a helper-returned status value listed in its parent entry;
3. a generated INI/JSON data schema; or
4. a documented exclusion above.

Any future output added outside these mechanisms will require a new audit
pass; this document is intentionally source-version specific.

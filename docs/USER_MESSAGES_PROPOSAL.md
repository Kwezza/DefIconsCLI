# DefIconsCLI user message improvement proposal

**Status:** PENDING REVIEW  
**Proposal date:** 26 November 2026  
**Source baseline:** current workspace source plus
[`USER_MESSAGES_AUDIT.md`](USER_MESSAGES_AUDIT.md)  
**Scope:** user-visible messages, reports, warnings, errors and help text

This is a wording and design specification only. It does not authorise or
implement any source, behaviour, return-code, command-syntax or output-stream
change. All proposed changes remain pending approval.

## A. Executive summary

The 43 original audit families were reviewed and split into 74 individually
reviewable message or report variants. The split adds sub-identifiers without
discarding the original `MSG-###` reference.

| Measure | Count |
|---|---:|
| Original audit families reviewed | 43 |
| Individual messages/templates reviewed | 74 |
| Proposed changes | 61 |
| Messages recommended for retention | 13 |
| High-priority changes | 10 |
| Medium-priority changes | 37 |
| Low-priority changes | 14 |
| Wording-only changes | 23 |
| Changes requiring diagnostic or reporting logic | 15 |
| Output-stream changes requiring separate approval | 2 |

The most significant improvements are:

1. distinguish **validation passed**, **completed successfully** and
   **partially completed** in `CLONEICON`, `SETICON` and `SETTOOL`;
2. correct active versus persistent icon terminology in help and inventory
   reports;
3. report `RESTORE` rollback and recovery states without claiming that files
   are safe when recovery is incomplete;
4. make selected source, affected path and unchanged scopes explicit in
   `IMPORT INI` and `DELETE`;
5. expose existing DOS error information consistently and identify paths
   where additional error capture is required;
6. remove repeated expected-fallback failures from normal output, subject to
   separately approved diagnostic logic;
7. improve `CHECK`, `INFO` and `TEST` readability while preserving their
   verified, inferred and unverified distinctions; and
8. make silent host utility failures report their underlying parser, import or
   merge error.

Runtime verification remains necessary for terminal wrapping, AmigaDOS fault
text, redirection, partial-write behaviour and rare transaction-failure
branches.

## B. DefIconsCLI message style guide

### B.1 Language and presentation

- Use British English in prose.
- Use sentence case for prose and title case for report labels.
- Preserve uppercase command names and keywords: `BACKUP`, `RESTORE`, `INI`,
  `DRYRUN`, `APPLY`, `SAVE`, `REPLACE`, `BEFORE` and `AFTER`.
- Preserve AmigaOS terminology such as DefIcons, Workbench, `ENV:`,
  `ENVARC:`, Default Tool and icon.
- Use plain ASCII text. Do not depend on colour, Unicode or ANSI formatting.
- Align report labels, but never truncate important paths.
- Target an 80-column Shell. Long paths and paths supplied by the user remain
  intact.
- Terminate complete errors and warnings with a period. Concise table rows
  and field values need not end with punctuation.

### B.2 Terminology

| Preferred term | Meaning |
|---|---|
| DefIcons database | The database containing file-type recognition rules. |
| Type definition | One entry in the recognition hierarchy. |
| Recognition rules | Rules used to identify a file format. |
| Default icon | The associated `def_*.info` file. |
| Dedicated default icon | An icon directly associated with a type. |
| Inherited default icon | An icon obtained from an ancestor type. |
| Fallback icon | An icon used when a dedicated or inherited icon is unavailable. |
| Default Tool | The application associated with an icon. |
| Active | Current environment accessed through `ENV:`. |
| Persistent | Saved environment accessed through `ENVARC:`. |
| Database backup | A verified copy of the recognition database. |

Do not use `preferences` when `DefIcons database`, `Default Tool` or
`default icon` identifies the affected data more precisely.

### B.3 Operation modes

| Mode | Description |
|---|---|
| `DRYRUN` | Validate and report the proposed changes without committing them. |
| `APPLY` | Update the active environment only. The change may be lost after a restart. |
| `SAVE` | Update the persistent and active environments. |

Updating an active icon file must not be described as refreshing a live
Workbench view. Filesystem inspection must not be described as inspection of
the live Workbench cache.

### B.4 Outcome words

| Outcome | Use |
|---|---|
| Validation passed | A dry run or check has found no blocking problem. |
| Validation failed | A dry run or check cannot proceed. |
| Completed successfully | All required targets were updated and verified. |
| Partially completed | At least one intended result was committed but another required result was not. |
| Failed | The operation could not complete the intended result. |
| Refused | The operation was not attempted because a precondition or safety rule rejected it. |

A dry run must not say `SUCCESS`. A partial operation must not end with an
unqualified success statement.

### B.5 Severity and errors

Use this hierarchy for production messages:

```text
DefIconsCLI: Error: <operation failed>.
DefIconsCLI: Warning: <non-blocking condition>.
DefIconsCLI: Info: <expected or contextual state>.
```

An error should state, where available:

1. the failed operation;
2. the affected file or path;
3. the known reason;
4. the numeric DOS error and its fault text;
5. whether a change was committed; and
6. a safe next action.

If the DOS fault text is not currently captured or rendered, the proposal is
classified as additional diagnostic work. An implementation must preserve the
original DOS error before any later AmigaDOS call can overwrite `IoErr()`.

## C. Design decisions and exclusions

1. No progress messages, bars, percentages, stage notifications or timing
   options are proposed. `MSG-043.01` is retained with the decision:
   **No changes required. Progress reporting is intentionally omitted.**
2. `MSG-006.01` retains the strong unsupported-Workbench warning, including
   the possibility of crashes or resets and the invocation-only scope.
3. The INI and JSON schemas in `MSG-041.01` and `MSG-042.01` are unchanged.
4. `LIST FLAT` remains bare type names only. It receives no heading, summary,
   warnings or decorative text.
5. User-supplied path spelling is preserved. Canonical built-in path spelling
   is consistent only where the text is owned by DefIconsCLI.
6. Moving successful `BACKUP` and `RESTORE` reports from stderr to stdout is
   listed separately. It is not approved by this proposal.
7. No command syntax, keyword, accepted option, return code or internal status
   enumeration is changed.
8. No recommendation to probe `ENV:`, the live Workbench cache or new
   filesystem locations is introduced.
9. Exported INI and JSON documents are treated as data formats, not ordinary
   prose reports.

## D. Proposal index

Priorities are `High`, `Medium`, `Low`, or `None`. `Functional` means the
entry needs more than text or formatting work. Every non-retained entry is
`PENDING REVIEW`.

| Proposal ID | Command/feature | Priority | Change type | Status |
|---|---|---|---|---|
| MSG-001.01 | Help | Low | Help correction, terminology | Pending |
| MSG-002.01-.03 | Startup dispatch | Low | Wording only | Pending |
| MSG-003.01-.07 | Argument validation | Low | Wording/terminology | Pending |
| MSG-004.01 | Length validation | None | No change | Retain |
| MSG-005.01 | Unsupported Workbench | None | No change | Retain |
| MSG-006.01 | `UNSAFE` | Medium | Wording only | Pending |
| MSG-007.01-.02 | Database discovery | Medium | Diagnostics, conditional | Pending |
| MSG-008.01-.03 | Parse/export failures | Medium | Terminology, diagnostics | Pending |
| MSG-009.01 | Unknown/ambiguous type | None | No change | Retain |
| MSG-010.01-.02 | Shared command failures | Medium | Diagnostics, wording | Pending |
| MSG-011.01 | `CHECK` report | Low | Report formatting | Pending |
| MSG-012.01 | `CHECK` findings | Medium | Report formatting | Pending |
| MSG-013.01 | `TEST` report | Medium | Report formatting | Pending |
| MSG-014.01-.02 | `LIST` | Low/None | Wording; retain `FLAT` | Pending/retain |
| MSG-015.01-.02 | `LIST ICONS`/`INHERITED` | High | Terminology/report | Pending |
| MSG-016.01 | `INFO` | Medium | Report formatting | Pending |
| MSG-017.01-.04 | `CLONEICON` | High | Outcome/report mapping | Pending |
| MSG-018.01-.02 | `CLONEICON` errors | Medium | Wording, diagnostics | Pending |
| MSG-019.01-.04 | `SETICON`/`SETTOOL` | High | Outcome/report mapping | Pending |
| MSG-020.01-.02 | Mutation diagnostics | Low/None | Wording; retain warning | Pending/retain |
| MSG-021.01 | DOS fallback diagnostics | Medium | Conditional/diagnostic | Pending |
| MSG-022.01 | `BACKUP` protection | None | No change | Retain |
| MSG-023.01-.02 | `BACKUP` failures | Medium/High | Wording, diagnostic | Pending |
| MSG-024.01 | `BACKUP` success | Low | Stream change | Pending |
| MSG-025.01-.02 | `RESTORE` preparation | High | Diagnostic | Pending |
| MSG-026.01-.02 | `RESTORE` recovery | High | Report/diagnostic | Pending |
| MSG-027.01 | `RESTORE` success | Low | Stream change | Pending |
| MSG-028.01-.03 | IMPORT/DELETE input | Medium | Wording/conditional | Pending |
| MSG-029.01-.02 | Staged output | Medium | Terminology/diagnostic | Pending |
| MSG-030.01 | Compatibility warning | None | No change | Retain |
| MSG-031.01-.03 | Merge failures | Medium | Terminology/diagnostic | Pending |
| MSG-032.01 | Structural refusals | None | No change | Retain |
| MSG-033.01-.02 | `IMPORT INI` success | Medium | Report formatting | Pending |
| MSG-034.01 | `DELETE` success | Low | Report formatting | Pending |
| MSG-035.01 | Host utility help | None | No change | Retain |
| MSG-036.01 | Host exporters | Medium | Diagnostics | Pending |
| MSG-037.01 | Host INI merge | High | Diagnostics | Pending |
| MSG-038.01 | Host merge success | None | No change | Retain |
| MSG-039.01 | Host JSON merge | Medium | Terminology/diagnostic | Pending |
| MSG-040.01 | Host validators | Low | Terminology | Pending |
| MSG-041.01 | INI schema | None | Protected format | Retain |
| MSG-042.01 | JSON schema | None | Protected format | Retain |
| MSG-043.01 | Progress | None | Intentional omission | Retain |

### Review-unit mapping

Families with several messages are divided as follows:

| Family | Individual units |
|---|---|
| MSG-002 | `.01` ReadArgs failure; `.02` unsupported command; `.03` compatibility diagnostic write failure |
| MSG-003 | `.01` TEST/EXPORT; `.02` IMPORT; `.03` DELETE; `.04` BACKUP/RESTORE; `.05` TEST/INFO/CHECK; `.06` CLONEICON/SETICON/SETTOOL; `.07` LIST |
| MSG-007 | `.01` complete discovery failure; `.02` successful persistent fallback |
| MSG-008 | `.01` database parse; `.02` INI export; `.03` output flush |
| MSG-010 | `.01` command/library/output failures; `.02` unreliable icon inspection |
| MSG-014 | `.01` tree/verbose report; `.02` machine-readable flat list |
| MSG-015 | `.01` LIST ICONS; `.02` LIST INHERITED |
| MSG-017 | `.01` DRYRUN; `.02` APPLY; `.03` SAVE success; `.04` refused/partial/failed |
| MSG-018 | `.01` refusal/no-write branch; `.02` DOS or partial branch |
| MSG-019 | `.01` DRYRUN; `.02` APPLY; `.03` SAVE success; `.04` refused/partial/failed |
| MSG-020 | `.01` unresolved Default Tool warning; `.02` mutation failure |
| MSG-023 | `.01` reported BACKUP failures; `.02` silent staging-path failure |
| MSG-025 | `.01` reported RESTORE preparation failures; `.02` staged write/flush failure |
| MSG-026 | `.01` commit and rollback summary; `.02` incomplete rollback/recovery |
| MSG-028 | `.01` input read; `.02` output protection; `.03` fallback discovery |
| MSG-029 | `.01` staging/write/verification; `.02` cleanup failures |
| MSG-031 | `.01` input/parse/selection; `.02` merge/delete refusal; `.03` sizing/serialisation |
| MSG-033 | `.01` REPLACE report; `.02` insertion report |

All other families contain one complete unit and use `.01`.

## E. Detailed message proposals

Examples in this section are illustrative, not runtime captures.

### 1. Startup, compatibility and help

#### MSG-001.01 - Complete usage text

- **Command or feature:** Invalid arguments and rejected options.
- **Priority:** Low.
- **Change classification:** Help correction; terminology correction.
- **Current message:** the complete block in `print_usage`:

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

- **Proposed message:** retain the complete syntax exactly, but replace the
  description block with:

```text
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
  CLONEICON        Create a dedicated default icon from an inherited icon
  SETICON          Install a supplied default icon for a type
  SETTOOL          Set a default icon's Default Tool
  UNSAFE           Allow this invocation on Workbench below V47
```

- **Example current output:** `LIST INHERITED List types without a direct active icon`.
- **Example proposed output:** `LIST INHERITED List types without a dedicated persistent default icon`.
- **Justification:** corrects non-standard English, the active/persistent
  mismatch and implementation-oriented `native provider` wording.
- **Source references:**
  [`src/main.c`](../src/main.c), `print_usage`, lines 33-70.
- **Implementation considerations:** multiple literal replacements only.
  `LIST FLAT` remains machine-readable. Existing help-output tests should be
  updated only after approval.
- **Approval status:** `PENDING REVIEW`.

#### MSG-002.01-.03 - Startup diagnostics

- **Command or feature:** ReadArgs failure, unsupported command and diagnostic
  write failure.
- **Priority:** Low.
- **Change classification:** Wording only.
- **Current message:**

```text
DefIconsCLI: invalid command-line arguments\n
DefIconsCLI: unsupported command: %s\n
DefIconsCLI: failed writing Workbench compatibility diagnostic\n
```

- **Proposed message:**

```text
DefIconsCLI: Error: Invalid command-line arguments.
DefIconsCLI: Error: Unsupported command: %s.
DefIconsCLI: Error: Cannot write the Workbench compatibility diagnostic.
```

Illustrative replacements correspond to `.01`, `.02` and `.03`, respectively.

- **Example current output:** `DefIconsCLI: unsupported command: FROB`.
- **Example proposed output:** `DefIconsCLI: Error: Unsupported command: FROB.`
- **Justification:** one visible severity convention and complete-sentence
  punctuation.
- **Source references:** [`src/main.c`](../src/main.c), `main`, lines
  334-359 and 712-716.
- **Implementation considerations:** wording only. The command token remains
  preserved as supplied.
- **Approval status:** `PENDING REVIEW`.

#### MSG-003.01-.07 - Argument validation

- **Command or feature:** command-specific option validation.
- **Priority:** Low.
- **Change classification:** Wording and terminology correction.
- **Current message:** the complete logical groups are:

```text
DefIconsCLI: EXPECT is only valid with TEST\n
DefIconsCLI: EXPORT requires INI and accepts only TYPE=<name> and DATABASE=<path>\n

DefIconsCLI: IMPORT requires INI\n
DefIconsCLI: IMPORT INI requires FILE=<ini-file>\n
DefIconsCLI: IMPORT INI FILE value is empty\n
DefIconsCLI: IMPORT INI requires OUTPUT=<prefs-file>\n
DefIconsCLI: IMPORT INI OUTPUT value is empty\n
DefIconsCLI: IMPORT INI DATABASE value is empty\n
DefIconsCLI: IMPORT INI accepts FILE, DATABASE, REPLACE or one positioning mode, and OUTPUT\n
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

DefIconsCLI: Error: DATABASE cannot be used with TEST.
TEST operates exclusively on the active DefIcons database.
DefIconsCLI: TEST requires <filename> and optionally EXPECT <type>\n
DefIconsCLI: INFO requires TYPE=<name> and optionally DATABASE=<path>\n
DefIconsCLI: CHECK accepts only VERBOSE, TYPE=<name>, and DATABASE=<path>\n

DefIconsCLI: CLONEICON requires TYPE=<name> and at most one mode\n
DefIconsCLI: %s requires TYPE and its matching ICON/TOOL argument, with at most one mode\n

DefIconsCLI: LIST accepts only one display mode and DATABASE=<path>\n
DefIconsCLI: unsupported LIST mode: %s\n
```

- **Proposed message:** retain every accepted syntax and restriction. Apply
  this presentation to all seven subfamilies:

```text
DefIconsCLI: Error: EXPECT is only valid with TEST.
DefIconsCLI: Error: EXPORT requires INI and accepts only TYPE=<name> and DATABASE=<path>.

DefIconsCLI: Error: IMPORT requires INI.
DefIconsCLI: Error: IMPORT INI requires FILE=<ini-file>.
DefIconsCLI: Error: The IMPORT INI FILE value is empty.
DefIconsCLI: Error: IMPORT INI requires OUTPUT=<prefs-file>.
DefIconsCLI: Error: The IMPORT INI OUTPUT value is empty.
DefIconsCLI: Error: The IMPORT INI DATABASE value is empty.
DefIconsCLI: Error: IMPORT INI accepts FILE, DATABASE, REPLACE or one positioning mode, and OUTPUT.
DefIconsCLI: Error: IMPORT INI arguments must not be repeated.
DefIconsCLI: Error: IMPORT INI BEFORE requires a type name.
DefIconsCLI: Error: IMPORT INI AFTER requires a type name.
DefIconsCLI: Error: IMPORT INI positioning modes are mutually exclusive.
DefIconsCLI: Error: IMPORT INI FIRST and LAST do not accept values.
DefIconsCLI: Error: IMPORT INI REPLACE does not accept a value.
DefIconsCLI: Error: IMPORT INI REPLACE cannot be combined with positioning.

DefIconsCLI: Error: DELETE requires TYPE=<name>.
DefIconsCLI: Error: The DELETE TYPE value is empty.
DefIconsCLI: Error: DELETE requires OUTPUT=<prefs-file>.
DefIconsCLI: Error: The DELETE OUTPUT value is empty.
DefIconsCLI: Error: The DELETE DATABASE value is empty.
DefIconsCLI: Error: DELETE accepts only TYPE, DATABASE, and OUTPUT.
DefIconsCLI: Error: DELETE arguments must not be repeated.

DefIconsCLI: Error: BACKUP and RESTORE require FILE=<backup-file>.
DefIconsCLI: Error: FILE=<backup-file> must not be empty.
DefIconsCLI: Error: DATABASE=<path> must not be empty.
DefIconsCLI: Error: BACKUP and RESTORE accept only FILE=<backup-file> and DATABASE=<path>.
DefIconsCLI: Error: Duplicate FILE or DATABASE argument.
DefIconsCLI: Error: BACKUP requires FILE=<backup-file> and accepts only DATABASE=<path>.
DefIconsCLI: Error: RESTORE requires FILE=<backup-file> and accepts only DATABASE=<path>.

DefIconsCLI: Error: DATABASE cannot be used with TEST.
TEST reads only the active DefIcons database.
DefIconsCLI: Error: TEST requires <filename> and optionally EXPECT <type>.
DefIconsCLI: Error: INFO requires TYPE=<name> and optionally DATABASE=<path>.
DefIconsCLI: Error: CHECK accepts only VERBOSE, TYPE=<name>, and DATABASE=<path>.

DefIconsCLI: Error: CLONEICON requires TYPE=<name> and at most one mode.
DefIconsCLI: Error: %s requires TYPE and the matching ICON or TOOL argument,
with at most one mode.
DefIconsCLI: Error: LIST accepts only one display mode and DATABASE=<path>.
DefIconsCLI: Error: Unsupported LIST mode: %s.
```

Every listed line retains its current condition and placeholder.

- **Example current output:** `DefIconsCLI: IMPORT INI requires FILE=<ini-file>`.
- **Example proposed output:** `DefIconsCLI: Error: IMPORT INI requires FILE=<ini-file>.`
- **Justification:** removes the exceptional double severity and standardises
  punctuation. `prefs-file` placeholders remain because they are established
  command syntax and are not wording.
- **Source references:** [`src/main.c`](../src/main.c), `main`, lines 382-757;
  [`src/deficons_import_args.c`](../src/deficons_import_args.c), lines
  239-350; [`src/deficons_backup_args.c`](../src/deficons_backup_args.c),
  lines 121-143.
- **Implementation considerations:** helper-returned status strings must be
  updated consistently. The outer prefix must not add a second `Error:`.
- **Approval status:** `PENDING REVIEW`.

#### MSG-006.01 - `UNSAFE` warning

- **Command or feature:** Unsupported Workbench override.
- **Priority:** Medium.
- **Change classification:** Wording only.
- **Current message:**

```text
DefIconsCLI: WARNING: UNSAFE compatibility override enabled.
DefIconsCLI: WARNING: the installed Workbench is below the supported V%lu minimum.
workbench.library V%u.%u; Exec V%u.%u; DOS V%u.%u
DefIconsCLI: WARNING: continuing may crash or reset the Amiga; this override applies only to this invocation.
```

- **Proposed message:**

```text
DefIconsCLI: Warning: UNSAFE compatibility override enabled.
DefIconsCLI: Warning: The installed Workbench is below the supported V%lu minimum.
workbench.library V%u.%u; Exec V%u.%u; DOS V%u.%u
DefIconsCLI: Warning: Continuing may crash or reset the Amiga. This override
applies only to this invocation.
```

- **Example current output:** the four lines above with V47 and detected
  versions.
- **Example proposed output:** the same safety information with title-case
  severity and separate sentences.
- **Justification:** preserves the established safety decision while matching
  the severity convention and improving readability.
- **Source references:** [`src/deficons_workbench.c`](../src/deficons_workbench.c),
  `deficons_workbench_print_diagnostic`, lines 106-120.
- **Implementation considerations:** wording only. Do not remove the warning
  for read-only commands.
- **Approval status:** `PENDING REVIEW`.

### 2. Database discovery and parsing

#### MSG-007.01 - Complete database-discovery failures

- **Current message:**

```text
DefIconsCLI: active DefIcons database %s is unavailable (DOS error %ld); hierarchy information omitted
DefIconsCLI: cannot open DefIcons database %s (DOS error %ld)
DefIconsCLI: no DefIcons database found in ENV:, ENVARC:, or %s
DefIconsCLI: cannot open DefIcons database in ENV:, ENVARC:, or %s (DOS error %ld)
DefIconsCLI: insufficient memory to read database
DefIconsCLI: database exceeds the %lu-byte limit
DefIconsCLI: read failed for %s (DOS error %ld)
```

- **Priority:** Medium.
- **Change classification:** Additional diagnostic information; conditional
  reporting change.
- **Proposed message:**

```text
DefIconsCLI: Warning: The active DefIcons database is unavailable.
  File: %s
  DOS error: %ld (fault text when available)
  Type hierarchy: Not included in the TEST report.

DefIconsCLI: Error: Cannot open the DefIcons database.
  File: %s
  DOS error: %ld (fault text when available)

DefIconsCLI: Error: No DefIcons database was found.
  Searched: ENV:, ENVARC:, %s

DefIconsCLI: Error: Cannot open a DefIcons database.
  Searched: ENV:, ENVARC:, %s
  DOS error: %ld (fault text when available)

DefIconsCLI: Error: Insufficient memory to read the DefIcons database.
DefIconsCLI: Error: The DefIcons database exceeds the %lu-byte limit.
DefIconsCLI: Error: Cannot read the DefIcons database.
  File: %s
  DOS error: %ld (fault text when available)
```

- **Example current output:** `DefIconsCLI: no DefIcons database found in ENV:, ENVARC:, or SYS:Prefs/Env-Archive/deficons.prefs`.
- **Example proposed output:**

```text
DefIconsCLI: Error: No DefIcons database was found.
  Searched: ENV:, ENVARC:, SYS:Prefs/Env-Archive/deficons.prefs
```

- **Justification:** separates operation, paths and reason; DOS fault text is
  proposed separately because it is not currently rendered.
- **Source references:** [`src/main.c`](../src/main.c), `read_database` and
  `main`, lines 206-230 and 916-977.
- **Implementation considerations:** wording is straightforward; the fault
  text requires a new diagnostic lookup. Preserve the actual last relevant
  DOS error.
- **Approval status:** `PENDING REVIEW`.

#### MSG-007.02 - Successful fallback

- **Current message:** `DefIconsCLI: active database unavailable; using saved snapshot %s`.
- **Priority:** Medium.
- **Change classification:** Conditional reporting; terminology.
- **Proposed message:**

```text
DefIconsCLI: Info: Active database unavailable.
Using persistent database: %s
```

- **Example proposed/current values:** current uses
  `ENVARC:DefIcons.prefs`; proposed preserves that selected path as supplied
  by discovery.
- **Justification:** describes fallback as expected context, not another
  unexplained error. It must appear only after fallback is valid.
- **Source references:** [`src/main.c`](../src/main.c), `main`, lines 980-986;
  database search at lines 167-230.
- **Implementation considerations:** suppressing preceding low-level
  object-not-found messages is a separate `MSG-021.01` diagnostic change.
- **Approval status:** `PENDING REVIEW`.

#### MSG-008.01-.03 - Parse, INI-export and flush failures

- **Priority:** Medium.
- **Change classification:** Terminology; additional diagnostic information.
- **Current message:**

```text
DefIconsCLI: %s in %s at byte %lu[(detail %lu)]\n
DefIconsCLI: %s at byte %lu[(DOS error %ld)]\n
DefIconsCLI: failed flushing INI output (DOS error %ld)\n
```

- **Proposed message:**

```text
DefIconsCLI: Error: Cannot parse the DefIcons database.
  File: %s
  Reason: %s
  Byte: %lu
  Detail: %lu

DefIconsCLI: Error: Cannot export INI output.
  Reason: %s
  Byte: %lu
  DOS error: %ld

DefIconsCLI: Error: Cannot flush the INI output.
  DOS error: %ld (fault text when available)
```

Optional lines are omitted only when their value is unavailable. The second
template covers `MSG-008.02`; the third covers `.03`.

- **Example proposed output:** a file path, `truncated DefIcons database`,
  byte 48 and its parser detail.
- **Justification:** users receive an operation and labelled data instead of
  an unexplained `detail`.
- **Source references:** [`src/main.c`](../src/main.c), `main`, lines
  1011-1101; [`src/deficons_parser.c`](../src/deficons_parser.c), lines
  748-773; [`src/deficons_ini.c`](../src/deficons_ini.c), lines 1842-1872.
- **Implementation considerations:** parser status strings should remain
  available. Mapping parser detail values to a user explanation requires
  further investigation.
- **Approval status:** `PENDING REVIEW`.

#### MSG-010.01-.02 - Shared command and inspection failures

- **Current message:**

```text
DefIconsCLI: failed writing list to stdout
DefIconsCLI: cannot open icon.library
DefIconsCLI: insufficient memory to initialize icon inspection
DefIconsCLI: failed writing CLONEICON output
DefIconsCLI: SETICON/SETTOOL require icon.library version 44 or newer
DefIconsCLI: insufficient memory during icon inspection
DefIconsCLI: failed writing inspection output
DefIconsCLI: one or more icon files could not be inspected reliably
```

- **Priority:** Medium.
- **Change classification:** Wording; additional diagnostic information.
- **Proposed message:** use `DefIconsCLI: Error:` consistently:

```text
DefIconsCLI: Error: Cannot write the LIST report to stdout.
DefIconsCLI: Error: Cannot open icon.library.
DefIconsCLI: Error: Insufficient memory to initialise icon inspection.
DefIconsCLI: Error: Cannot write the CLONEICON report.
DefIconsCLI: Error: SETICON and SETTOOL require icon.library V44 or newer.
DefIconsCLI: Error: Insufficient memory during icon inspection.
DefIconsCLI: Error: Cannot write the inspection report.
DefIconsCLI: Error: One or more icon files could not be inspected reliably.
```

For `.02`, conditionally repeat the affected type/path lines already known
from the command report:

```text
  Type: %s
  Path: %s
  DOS error: %ld
```

- **Example proposed output:** `Cannot write the LIST report to stdout.`,
  followed by any independently captured final-state information.
- **Justification:** British spelling and a consistent error prefix. Detailed
  failed-icon paths require additional data, but no new filesystem probing is
  proposed.
- **Source references:** [`src/main.c`](../src/main.c), `main`, lines
  1144-1360.
- **Implementation considerations:** `.01` is wording only. `.02` requires
  aggregation of already recorded resolution failures on non-CHECK paths.
- **Approval status:** `PENDING REVIEW`.

### 3. LIST and icon inventory

#### MSG-011.01 - `CHECK` summary report

- **Priority:** Low.
- **Change classification:** Report formatting.
- **Current message:** complete `CHECK` report from
  `command_check`, including:

```text
DefIconsCLI %s - Configuration Check

Database: %s

DATABASE
  Structure:             OK (production parser)
  Recognition types:    %lu
  Hierarchy:             OK (production parser)

ICONS
  Types checked:         %lu
  Direct icons:          %lu
  Inherited types:       %lu
  Generic fallbacks:     %lu
  Missing icons:         %lu
  Invalid icons:         %lu
  Unique icons inspected: %lu

DEFAULT TOOLS
  Unique tools checked:  %lu
  Tools found:           %lu
  Missing tools:         %lu
  Unverified tools:      %lu

RESULT
  Errors:                %lu
  Warnings:              %lu
  Unverified:            %lu

No files modified.
```

Every existing counter remains present.

- **Proposed message:**

```text
DefIconsCLI %s - Configuration Check

Database: %s

DATABASE
  Structure:             Valid
  Recognition types:     %lu
  Type hierarchy:        Valid

ICONS
  Types checked:         %lu
  Direct icons:          %lu
  Inherited types:       %lu
  Generic fallbacks:     %lu
  Missing icons:         %lu
  Invalid icons:         %lu
  Unique icons inspected:%lu

DEFAULT TOOLS
  Unique tools checked:  %lu
  Tools found:           %lu
  Missing tools:         %lu
  Unverified tools:      %lu

RESULT
  Errors:                %lu
  Warnings:              %lu
  Unverified:            %lu

No files modified.
```

- **Example current/proposed output:** replace `OK (production parser)` with
  `Valid`.
- **Justification:** retains all counters but removes parser terminology and
  makes the hierarchy label specific.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `command_check`, lines 61-139.
- **Implementation considerations:** formatting only. Terminal wrapping should
  be checked at 80 columns.
- **Approval status:** `PENDING REVIEW`.

#### MSG-012.01 - `CHECK` finding

- **Priority:** Medium.
- **Change classification:** Report formatting.
- **Current message:**

```text
FINDINGS
  %s TYPE=%s
    Source: %s
    Path: %s
    %s [(DOS error %ld)]
```

- **Proposed message:**

```text
FINDINGS
  %s: TYPE=%s
    Source:  %s
    Path:    %s
    Detail:  %s
    DOS error: %ld
```

`DOS error` is omitted only when the current finding has no DOS error.

- **Example current output:** `WARNING TYPE=sound`, then an unlabeled detail.
- **Example proposed output:** `WARNING: TYPE=sound`, then
  `Detail: Default Tool path exists.`
- **Justification:** important details become scannable while preserving all
  available information.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `print_check_finding`, lines 15-57.
- **Implementation considerations:** formatting only.
- **Approval status:** `PENDING REVIEW`.

#### MSG-015.01-.02 - Persistent icon inventories

- **Command or feature:** `LIST ICONS` and `LIST INHERITED`.
- **Priority:** High.
- **Change classification:** Help correction; terminology; report formatting.
- **Current message:** complete headers:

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

followed by compact rows and totals.

- **Proposed message:**

```text
DefIconsCLI %s
Database: %s
Scope: Persistent default icons (ENVARC:Sys)
Basis: Filesystem-derived; not the live Workbench cache
Active icons: Not inspected
Use INFO TYPE=<name> to inspect active icon metadata.
```

and:

```text
DefIconsCLI %s
Database: %s
Scope: Persistent default icons (ENVARC:Sys)
Basis: Filesystem-derived; not the live Workbench cache
Types without a verified dedicated persistent icon:
```

Retain the current row fields, but use:

```text
%s | persistent data=%s %s | source=%s | logical=%s |
physical=%s | Default Tool=%s
```

- **Example current output:**
  `sound | PERSISTENT data=PERSISTENT OWN source=sound logical=ENV:Sys/def_sound logical=ENV:Sys/def_sound physical=RAM:T/def_sound.info tool=Run | ACTIVE=NOT INSPECTED`.
- **Example proposed output:** the same values with `Scope: Persistent` stated
  once in the header, reducing each row to the persistent result.
- **Justification:** the current implementation does not probe `ENV:` for
  these commands. A header-level scope is less misleading and less dense.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `print_icon_list_header`, `command_list_icons` and
  `command_list_inherited`, lines 498-679.
- **Implementation considerations:** row format changes may affect human
  readers. Do not add output to scripts relying on `LIST FLAT`.
- **Approval status:** `PENDING REVIEW`.

### 4. INFO

#### MSG-016.01 - `INFO` report

- **Priority:** Medium.
- **Change classification:** Report formatting; terminology.
- **Current message:**

```text
ACTIVE/PERSISTENT icon status: %s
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

- **Proposed message:**

```text
ACTIVE (ENV:Sys) - %s
  Source type:  %s
  Logical path: %s
  Physical path:%s
  Icon type:    %d
  Default Tool: %s
  DOS error:    %ld

PERSISTENT (ENVARC:Sys) - %s
  Source type:  %s
  Logical path: %s
  Physical path:%s
  Data source:  SYS:Prefs/Env-Archive fallback
  Icon type:    %d
  Default Tool: %s
  DOS error:    %ld

Active/persistent association: %s
```

Conditional fields are omitted when not applicable, as today.

- **Example proposed output:** `ACTIVE (ENV:Sys) - OWN`, with one heading
  instead of `ACTIVE icon status` plus a second scope line.
- **Justification:** removes duplicated labels and makes the two scopes easier
  to compare.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `print_resolution_line` and `command_info`, lines 425-467 and 683-748.
- **Implementation considerations:** report formatting only. Preserve status
  values and fallback provenance.
- **Approval status:** `PENDING REVIEW`.

### 5. CHECK and TEST

See `MSG-011.01` and `MSG-012.01` for `CHECK`.

#### MSG-013.01 - Native identification report

- **Priority:** Medium.
- **Change classification:** Report formatting.
- **Current message:** complete report headed `Native identification test`,
  including identification/hook/type/hierarchy fields; conditional DOS and
  identification errors; `FILE-ASSOCIATED ICON`; `NATIVE DEFAULT TEMPLATE`;
  `INFERRED TEMPLATE CANDIDATES`; optional expected-type result; and
  `No files modified.` on successful report completion.
- **Proposed message:**

```text
DefIconsCLI %s - File identification test

File:              %s
Identification:    %s
Identification hook: %s
Identified type:   %s
Parent type:       %s
Root category:     %s
Real .info file:   %s
Hierarchy source:  %s

[DOS error:         %ld]
[Identification error: %ld]

FILE-ASSOCIATED ICON
  Available:       %s
  Kind:            %s
  Workbench type:  %s (%d)
  Default Tool:    %s
  Stack:           %lu
  Dimensions:      %ux%u
  ToolTypes:       %lu

NATIVE DEFAULT TEMPLATE
  Available:       Yes
  Kind:            %s
  Workbench type:  %s (%d)
  Default Tool:    %s
  Stack:           %lu
  Dimensions:      %ux%u
  ToolTypes:       %lu
    [1] %s
    [2] %s

INFERRED TEMPLATE CANDIDATES
  Basis: Filesystem and hierarchy inference only.
  Runtime icon source: Not established by this section.
  Active (ENV:Sys): %s; source=%s; logical=%s; candidate=%s
  Persistent (ENVARC:Sys): %s; source=%s; logical=%s; candidate=%s

[Expected type:   %s]
[Identified type: %s]
[Result:          PASS/FAIL]

No files modified.
```

The native template tooltype list contains as many indexed `%s` lines as are
reported by the icon. The two-item representation above is a complete
representative two-ToolType report; the unavailable-icon variation is
`Available: No (DOS error %ld)`.
Status values become sentence-style display values (`Missing file`,
`Identification failed`, and so on) without altering internal enums.

- **Example current output:** `Identification: MISSING FILE`.
- **Example proposed output:** `Identification: Missing file`.
- **Justification:** improves a long report without removing provenance or
  technical details.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `command_test`, `print_test_icon` and `print_test_resolution`, lines
  149-410.
- **Implementation considerations:** report formatting and display-value
  mapping. Runtime verification should confirm unavailable provider branches.
- **Approval status:** `PENDING REVIEW`.

### 6. CLONEICON

#### MSG-017.01 - `CLONEICON DRYRUN` report

- **Priority:** High.
- **Change classification:** Report formatting; outcome mapping.
- **Current message:** common `CLONEICON` report with `Status: SUCCESS`,
  `Action: Would create a dedicated icon`, then `No changes made.`
- **Proposed message:**

```text
DefIconsCLI %s

Database:           %s
Operation:          CLONEICON
Type:               %s
Mode:               DRYRUN
Status:             Validation passed

Source type:        %s
Source icon:        %s
Source status:      Valid
Source scope:       %s
Active target:      %s (not present)
Persistent target:  %s (not present)

Action:             Would create a dedicated default icon
No icon files changed.
```

- **Example current output:** `Status: SUCCESS` followed by `No changes made.`
- **Example proposed output:** `Status: Validation passed` followed by
  `No icon files changed.`
- **Justification:** a validation result cannot be mistaken for a committed
  modification. The narrower statement avoids assumptions about incidental
  environment cache materialisation.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `command_cloneicon`, lines 802-905; [`src/icon_clone.c`](../src/icon_clone.c),
  `icon_clone_status_name`, lines 557-573.
- **Implementation considerations:** display-only mapping from internal
  `ICON_CLONE_SUCCESS` when the mode is `DRYRUN`.
- **Approval status:** `PENDING REVIEW`.

#### MSG-017.02 - `CLONEICON APPLY`

- **Priority:** High.
- **Change classification:** Report formatting; outcome mapping.
- **Current message:** `Status: SUCCESS`, `Created for this session only`, and
  restart warning.
- **Proposed message:**

```text
Status:             Completed successfully

Results
  Active (ENV:):    Created and verified
  Persistent:       Not changed

Operation completed successfully.
This active icon may be lost after a restart.
```

- **Example proposed output:** active target `ENV:Sys/def_sound.info` shown
  as created; persistent target shown as unchanged.
- **Justification:** clearly limits `APPLY` to active state.
- **Source references:** [`src/commands.c`](../src/commands.c), lines 856-864.
- **Implementation considerations:** preserve target-state details.
- **Approval status:** `PENDING REVIEW`.

#### MSG-017.03 - `CLONEICON SAVE` success

- **Priority:** High.
- **Change classification:** Report formatting.
- **Current message:** `Status: SUCCESS` and `Action: Saved and activated`.
- **Proposed message:**

```text
Status:             Completed successfully

Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:):        Updated and verified

Operation completed successfully.
```

- **Example proposed output:** both target paths are listed with `CREATED` in
  the target-details section, followed by the result summary.
- **Justification:** `verified` is supported for files; `activated` could imply
  a live Workbench refresh.
- **Source references:** [`src/commands.c`](../src/commands.c), lines 865-868;
  `icon_clone_run_with_roots` in [`src/icon_clone.c`](../src/icon_clone.c).
- **Implementation considerations:** report formatting only if target states
  are already sufficient.
- **Approval status:** `PENDING REVIEW`.

#### MSG-017.04 - Refused, partial and failed reports

- **Priority:** High.
- **Change classification:** Outcome mapping; report formatting.
- **Current message:** `SUCCESS|REFUSED|PARTIAL|OUT OF MEMORY|ERROR`, plus
  `Persistent copy committed; active update did not complete` or
  `Active copy committed but the operation did not complete cleanly`.
- **Proposed message:**

```text
Status: Refused
Reason: %s
No existing icon was overwritten.

Status: Partially completed
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:):        Update failed

Operation partially completed.
The persistent default icon remains in place; the active icon was not
updated.

Status: Failed
Operation failed.
```

The active-first partial variant reverses the result lines:

```text
Results
  Persistent (ENVARC:): Update failed
  Active (ENV:):        Updated and verified

Operation partially completed.
```

- **Justification:** makes each committed and failed target explicit.
- **Source references:** [`src/commands.c`](../src/commands.c), lines 869-899;
  [`src/icon_clone.c`](../src/icon_clone.c), status functions lines 557-611.
- **Implementation considerations:** target status is available. The final
  sentence must be selected only from an actually committed target state.
- **Approval status:** `PENDING REVIEW`.

#### MSG-018.01-.02 - `CLONEICON` refusal/failure diagnostic

- **Priority:** Medium.
- **Change classification:** Wording; additional diagnostic information.
- **Current message:**

```text
DefIconsCLI: %s[ (DOS error %ld)].
[Destination: %s
]No changes made.
```

- **Proposed message:**

```text
DefIconsCLI: Error: %s.
  Destination: %s
  DOS error: %ld (fault text when available)

No icon files changed.
```

For a partial operation, replace the final line with:

```text
See the preceding partial-results report for changes that were committed.
```

- **Example current/proposed:** a dedicated existing icon points to the same
  destination; the proposed message labels it and keeps `No icon files
  changed` only on a verified no-write branch.
- **Justification:** avoids pairing a no-change assertion with a partial
  report and makes DOS details explicit.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `print_clone_error`, lines 750-801.
- **Implementation considerations:** `.02` requires rendered fault text.
  Guard the no-change line by target state.
- **Approval status:** `PENDING REVIEW`.

### 7. SETICON and SETTOOL

#### MSG-019.01-.04 - `SETICON`/`SETTOOL` report

- **Priority:** High.
- **Change classification:** Outcome mapping; report formatting; terminology.
- **Current message:** complete common report with mode, internal status,
  source/effective source, active and persistent Default Tool, policy, target
  states, optional backups and one of:

```text
No changes made.
Only the active ENV: icon is changed.
Persistent result is retained; active activation failed.
Restore from the reported backup, or rerun SAVE after fixing the active destination.
Persistent and active results verified.
```

- **Proposed message:** retain all existing fields, except:

```text
Persistent Default Tool:
Active Default Tool:
```

remain explicit, and final sections use:

DRYRUN:

```text
Status: Validation passed
Action: Would update the %s default icon/Default Tool
No icon files or Default Tools changed.
```

APPLY:

```text
Status: Completed successfully
Results
  Active (ENV:): Updated and verified
  Persistent (ENVARC:): Not changed

Operation completed successfully.
This active change may be lost after a restart.
```

SAVE:

```text
Status: Completed successfully
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:): Updated and verified

Operation completed successfully.
```

SAVE partial:

```text
Status: Partially completed
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:): Update failed

Operation partially completed.
Restore the active icon from the reported backup, or rerun SAVE after fixing
the active destination.
```

Refused/failure states use `Status: Refused` or `Status: Failed`. Do not
describe the `SAVE` partial state as an activation failure.

- **Example current/proposed:** dry-run `Status: SUCCESS` becomes
  `Status: Validation passed`.
- **Justification:** matches actual internal transaction states and
  consistently treats APPLY and SAVE across SETICON and SETTOOL.
- **Source references:** [`src/commands.c`](../src/commands.c),
  `command_icon_mutation`, lines 909-1029; [`src/icon_mutation.c`](../src/icon_mutation.c),
  status mapping lines 702-718.
- **Implementation considerations:** mode- and status-dependent display
  mapping; no return-code change. Backup restoration instructions must only
  appear when the report contains the relevant backup path.
- **Approval status:** `PENDING REVIEW`.

#### MSG-020.02 - Mutation failure

- **Priority:** Low.
- **Change classification:** Wording only.
- **Current message:**

```text
DefIconsCLI: %s failed[: %s][ (DOS error %ld)].
```

- **Proposed message:**

```text
DefIconsCLI: Error: %s failed.
  Reason: %s
  DOS error: %ld (fault text when available)
```

Optional reason and error lines follow current availability.

- **Example proposed output:** `DefIconsCLI: Error: SETTOOL failed.`, then
  `Reason: The selected source icon could not be validated.`
- **Justification:** keeps the report and diagnostic readable when both are
  produced.
- **Source references:** [`src/commands.c`](../src/commands.c), lines
  1013-1026.
- **Implementation considerations:** fault text is additional diagnostic work;
  basic formatting is wording-only.
- **Approval status:** `PENDING REVIEW`.

### 8. Shared DOS diagnostics

#### MSG-021.01 - Low-level DOS diagnostics

- **Priority:** Medium.
- **Change classification:** Conditional reporting; additional diagnostic
  information.
- **Current message:**

```text
DefIconsCLI: DOS operation=%s path=%s error=%ld fallback-attempted=%s
```

- **Proposed message:** for an unexpected access failure:

```text
DefIconsCLI: Warning: A filesystem lookup failed.
  Operation: %s
  Path: %s
  DOS error: %ld (fault text when available)
  Fallback: attempted/not attempted
```

Expected `Object not found` and `Directory not found` failures that lead to a
successful fallback should not be printed. They may still be captured
internally.

For complete fallback failure, print one consolidated final failure from
`MSG-007.01` or the owning command, followed by failed lookup detail only
when it adds information.

- **Example proposed output:** a normal successful active-to-persistent
  fallback prints only `MSG-007.02`.
- **Justification:** avoids developer-oriented noise while retaining genuine
  access failures.
- **Source references:** [`src/main.c`](../src/main.c), lines 226-230;
  [`src/icon_resolver_amiga.c`](../src/icon_resolver_amiga.c), lines 25-35
  and 103-188; [`src/icon_clone_amiga.c`](../src/icon_clone_amiga.c), lines
  14-22.
- **Implementation considerations:** requires classification of expected
  missing-object conditions and fault-text rendering. Do not suppress real
  access errors.
- **Approval status:** `PENDING REVIEW`.

### 9. BACKUP

#### MSG-023.01-.02 - `BACKUP` operational failures

- **Priority:** Medium (`.01`), High (`.02` silent path).
- **Change classification:** Wording; additional diagnostic information.
- **Current message:** the complete operational family:

```text
DefIconsCLI: failed closing %s (DOS error %ld)
DefIconsCLI: invalid %s: %s at byte %lu [(detail %lu)]
DefIconsCLI: insufficient memory to read source database
DefIconsCLI: cannot read source database %s (DOS error %ld)
DefIconsCLI: cannot open specified database %s (DOS error %ld)
DefIconsCLI: cannot create backup staging directory (DOS error %ld)
DefIconsCLI: cannot create staged backup (DOS error %ld)
DefIconsCLI: failed writing staged backup (DOS error %ld)
DefIconsCLI: staged backup failed verification (DOS error %ld)
DefIconsCLI: cannot create backup %s (DOS error %ld)
DefIconsCLI: completed backup failed verification (DOS error %ld)
```

- **Proposed message:** use:

```text
DefIconsCLI: Error: Cannot %s.
  File: %s
  DOS error: %ld (fault text when available)
```

with the specific current operation (`close`, `read`, `create staging
directory`, `write staged backup`, `verify staged backup`, `create backup`,
or `verify completed backup`). For validation:

```text
DefIconsCLI: Error: Invalid %s.
  Reason: %s
  Byte: %lu
  Detail: %lu
```

`MSG-023.02` adds the missing diagnostic:

```text
DefIconsCLI: Error: Cannot construct a staging path for the backup.
  Destination: %s
No backup file was created.
```

- **Example proposed output:** `Cannot verify the staged backup`, with the
  exact backup destination and DOS error.
- **Justification:** actionable operation/path information and closure of the
  silent `append_component` failure.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  `validate_database` and `deficons_backup_run`, lines 560-576 and 671-822.
- **Implementation considerations:** `.02` requires a new branch diagnostic.
  Most other lines are replacements; DOS fault text is functional work.
- **Approval status:** `PENDING REVIEW`.

#### MSG-024.01 - `BACKUP` success output stream

- **Current message:** the complete success report from `Source:` through
  `Backup completed successfully.` is written through the diagnostic wrapper
  to stderr.
- **Priority:** Low.
- **Change classification:** Output stream change.
- **Proposed message:** retain the text, with a title and explicit source:

```text
DefIconsCLI - BACKUP

Database: %s
Backup: %s
Types: %lu
Bytes copied: %lu
Backup verification: Passed

Backup completed successfully.
```

Write the report to stdout only if separately approved. If not approved, the
stream remains stderr.

- **Example proposed output:** the block above for `ENVARC:DefIcons.prefs`.
- **Justification:** reports a successfully verified operation, but scripts
  may depend on stderr.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  lines 808-822.
- **Implementation considerations:** tests, redirection and host callers must
  be audited before an output-stream change.
- **Approval status:** `PENDING REVIEW`.

### 10. RESTORE

#### MSG-025.01-.02 - `RESTORE` preparation

- **Priority:** High.
- **Change classification:** Additional diagnostic information.
- **Current message:** read/invalid/path/staging/recovery errors listed in
  `MSG-025`, plus a silent staged write/flush path.
- **Proposed message:**

```text
DefIconsCLI: Error: Cannot prepare the restore destination.
  Destination: %s
  Operation: %s
  DOS error: %ld (fault text when available)

No destination was modified.
```

`Operation` is one of: read backup, inspect parent, create staging directory,
create staged file, write staged file, verify staged file, preserve existing
destination, verify recovery copy, or remove recovery directory.

The `No destination was modified` statement is printed only before commit and
only when the implementation has not renamed a destination.

- **Example proposed output:** staged write failure names the intended
  destination and DOS error.
- **Justification:** the original operation silently returned on staged
  write/flush failure, and preparation errors currently vary in format.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  `prepare_destination`, lines 832-958.
- **Implementation considerations:** `.02` requires a dedicated diagnostic
  and state-aware final line. Fault text requires separate support.
- **Approval status:** `PENDING REVIEW`.

#### MSG-026.01 - Commit failure and rollback summary

- **Priority:** High.
- **Change classification:** Report formatting; diagnostic logic.
- **Current message:**

```text
DefIconsCLI: cannot preserve existing destination %s (DOS error %ld)
DefIconsCLI: cannot install restored destination %s (DOS error %ld)
DefIconsCLI: restored destination failed verification %s (DOS error %ld)
DefIconsCLI: restore failed; rollback %s
```

- **Proposed message:**

```text
DefIconsCLI: Error: Restore failed during %s.
  Destination: %s
  DOS error: %ld (fault text when available)

Restore result
  Persistent database: Original restored/Not attempted
  Active database:     Original restored/Not attempted

Operation failed.
```

- **Example proposed output:** if persistent commit completed and active
  commit failed, both entries show the verified rollback result.
- **Justification:** a single final summary distinguishes failed commit from
  the rollback outcome.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  `commit_destination` and `deficons_restore_run`, lines 976-1252.
- **Implementation considerations:** requires combining existing destination
  state into a final report. Never infer a successful rollback from intent.
- **Approval status:** `PENDING REVIEW`.

#### MSG-026.02 - Incomplete rollback and recovery files

- **Priority:** High.
- **Change classification:** Additional diagnostic information; report
  formatting.
- **Current message:**

```text
DefIconsCLI: rollback could not remove/restore %s (DOS error %ld)
DefIconsCLI: restore failed; rollback failed
DefIconsCLI: recovery files for %s are %s and %s
DefIconsCLI: %s did not originally exist; the failed rollback left the new file at %s
```

- **Proposed message:**

```text
Restore failed.

Recovery
  Persistent database: Original restored/Recovery required
  Active database:     Original restored/Recovery required

DefIconsCLI: Warning: Manual recovery is required.
Do not delete the recovery files.

Recovery files
  Destination: %s
  Held original: %s
  Recovery copy: %s
```

For a destination that did not originally exist:

```text
Destination: %s
The failed rollback left a newly created file at that destination.
```

- **Example proposed output:** exact active and persistent paths and their
  held/recovery files.
- **Justification:** this is the highest-risk state and must identify what is
  known and what remains unsafe.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  `rollback_destination` and recovery reporting, lines 1003-1056 and
  1211-1245.
- **Implementation considerations:** functional reporting. Cleanup must not
  remove files needed for manual recovery on incomplete rollback.
- **Approval status:** `PENDING REVIEW`.

#### MSG-027.01 - `RESTORE` success output stream

- **Current message:** complete verified restore report ending with restart
  qualification, written to stderr.
- **Priority:** Low.
- **Change classification:** Output stream change.
- **Proposed message:**

```text
DefIconsCLI - RESTORE

Restore source: %s
Types: %lu
Bytes restored: %lu

Destinations
  Persistent database: Verified - %s
  Active database:     Verified - %s

Database files restored successfully.
DefIcons may require a restart to load the restored recognition rules.
```

Write to stdout only if separately approved.

- **Example proposed output:** same values as current.
- **Justification:** successful reports conventionally use stdout, but a
  redirection compatibility decision is still required.
- **Source references:** [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c),
  lines 1263-1275.
- **Implementation considerations:** separate output-stream approval and
  redirection tests. Printing per-destination paths requires carrying the
  selected restore destinations into the final report; do not substitute
  inferred defaults for an explicit `DATABASE=` destination.
- **Approval status:** `PENDING REVIEW`.

### 11. IMPORT INI

#### MSG-028.01-.03 - Import and delete input diagnostics

- **Priority:** Medium.
- **Change classification:** Wording; conditional fallback reporting.
- **Current message:** the read, path-protection and fallback family from
  `read_input`, `check_output_path` and database discovery.
- **Proposed message:** selected input failures become:

```text
DefIconsCLI: Error: Cannot open/read %s.
  File: %s
  DOS error: %ld (fault text when available)
```

Path protection retains its specific reason:

```text
DefIconsCLI: Error: The output path is protected.
  Path: %s
No output was created.
```

For automatic database discovery, an expected missing candidate is not
printed. Print:

```text
DefIconsCLI: Info: Selected database: %s
```

only after successful selection, unless an earlier candidate failed for a
reason other than an expected missing-file condition.

- **Example current output:** several `cannot open DefIcons database` lines,
  then `using database ENVARC:DefIcons.prefs`.
- **Example proposed output:** `DefIconsCLI: Info: Selected database:
  ENVARC:DefIcons.prefs`.
- **Justification:** successful fallback should not resemble repeated
  failure.
- **Source references:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
  lines 30-102, 186-259 and 260-420.
- **Implementation considerations:** `.03` requires control over when
  candidate diagnostics are emitted. Retain unexpected DOS failures.
- **Approval status:** `PENDING REVIEW`.

#### MSG-029.01-.02 - Staged output and cleanup

- **Priority:** Medium.
- **Change classification:** Terminology; additional diagnostic information.
- **Current message:**

```text
DefIconsCLI: cannot create private output directory
DefIconsCLI: cannot create temporary output (DOS error %ld)
DefIconsCLI: failed writing staged preferences (DOS error %ld)
DefIconsCLI: failed closing merged preferences (DOS error %ld)
DefIconsCLI: temporary preferences failed verification (DOS error %ld)
DefIconsCLI: cannot install merged output %s (DOS error %ld)
DefIconsCLI: committed preferences failed verification (DOS error %ld)
DefIconsCLI: cannot remove temporary directory %s (DOS error %ld)
DefIconsCLI: failed removing invalid output %s (DOS error %ld)
```

- **Proposed message:**

```text
DefIconsCLI: Error: Cannot create the private staging directory.
  Parent: %s
  DOS error: %ld (when captured)
DefIconsCLI: Error: Cannot create/write/close/verify the staged output.
DefIconsCLI: Error: Cannot install the output database.
  File: %s
  DOS error: %ld
DefIconsCLI: Error: The committed output database failed verification.
  File: %s
  DOS error: %ld
DefIconsCLI: Warning: Cannot remove temporary directory %s.
  DOS error: %ld
DefIconsCLI: Error: Cannot remove the invalid output %s.
  DOS error: %ld
```

- **Example proposed output:** `Cannot create the private staging directory`
  with the DOS error already captured by `create_temp_directory`.
- **Justification:** replaces `preferences` with `database/output` and
  exposes currently omitted data.
- **Source references:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
  `write_output`, lines 424-530.
- **Implementation considerations:** `.01` uses an already captured DOS error;
  fault text and state-specific `file` data are additional work.
- **Approval status:** `PENDING REVIEW`.

#### MSG-031.01-.03 - Parse, merge and serialisation failures

- **Priority:** Medium.
- **Change classification:** Terminology; additional diagnostic information.
- **Current message:** invalid INI/database, selected database, replace/merge,
  sizing, serialisation and final-validation diagnostics.
- **Proposed message:**

```text
DefIconsCLI: Error: Invalid INI definition.
  File field: %s
  Reason: %s
  Line: %lu
  Byte: %lu

DefIconsCLI: Info: Selected database: %s

DefIconsCLI: Error: Cannot replace/merge/delete type '%s'.
  Reason: %s
  Detail: %lu
  Output: Not created

DefIconsCLI: Error: Cannot determine/write/validate the generated database.
  Reason: %s
  Output: Not created
```

`escaped characters %lu` is retained only for status values for which it
describes the compatibility limit. Otherwise label it `Status detail: %lu`.

- **Example current output:**
  `cannot merge type 'flac': parent type not found (escaped characters 0)`.
- **Example proposed output:** `Status detail: 0` is omitted unless the merge
  status interprets it.
- **Justification:** the same numeric field does not mean escaped characters
  for every merge result.
- **Source references:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
  lines 657-846 and 1008-1098; [`src/deficons_merge.c`](../src/deficons_merge.c),
  `deficons_merge_status_message`, lines 1619-1678.
- **Implementation considerations:** requires status-specific interpretation.
  No broad labels or unsupported explanations should be invented.
- **Approval status:** `PENDING REVIEW`.

#### MSG-033.01-.02 - `IMPORT INI` success reports

- **Priority:** Medium.
- **Change classification:** Report formatting; terminology.
- **Current message:** full REPLACE and insertion reports from
  `DefIconsCLI - IMPORT INI` through the source/installed/default-icon
  statements.
- **Proposed message:** retain all hierarchy, position, type-count and
  verification fields, but end with one unambiguous scope section:

```text
Result
  Output database: Created and verified
  Selected source database: Unchanged
  Active DefIcons database: Unchanged
  Default icons: Unchanged

Import completed successfully.
Output: %s
```

For replacement:

```text
Operation: REPLACE
Original recognition record: %lu bytes
Replacement recognition record: %lu bytes
[Recognition definition: Unchanged]
```

Use `Recognition types preserved: %lu` rather than `Recognition records
preserved` for insertion unless a record is the intended unit.

- **Example proposed output:** `Output database: Created and verified` followed
  by `Active DefIcons database: Unchanged`.
- **Justification:** a new output file is not confused with an installed
  database. The repeated `Original database unchanged` line is scoped.
- **Source references:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
  report construction lines 864-961.
- **Implementation considerations:** reorders presentation only. All claims
  are constrained to existing operations.
- **Approval status:** `PENDING REVIEW`.

### 12. DELETE

#### MSG-034.01 - `DELETE` success report

- **Priority:** Low.
- **Change classification:** Report formatting.
- **Current message:** the complete `DefIconsCLI - DELETE` report, including
  `Recognition records preserved: %lu`.
- **Proposed message:**

```text
DefIconsCLI - DELETE

Source database: %s
Type deleted: %s
Children: 0

Original types: %lu
Remaining types: %lu
Hierarchy validation: Passed
Output verification: Passed

Result
  Output database: Created and verified
  Selected source database: Unchanged
  Active DefIcons database: Unchanged
  Default icons: Unchanged

Output: %s
Deletion completed successfully.
```

- **Example proposed output:** the remaining type count is no longer also
  described as records preserved.
- **Justification:** clearer unit and precise output scope.
- **Source references:** [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c),
  lines 1104-1120.
- **Implementation considerations:** formatting only.
- **Approval status:** `PENDING REVIEW`.

### 13. Host utilities

#### MSG-036.01 - INI/JSON exporter errors

- **Priority:** Medium.
- **Change classification:** Additional diagnostic information; terminology.
- **Current message:** file open/read/close/size, overwrite, type lookup,
  parser, output and final-write templates. The INI exporter discards parser
  details in some paths; JSON includes them.
- **Proposed message:** retain the host utility's concise style, but use one
  complete form:

```text
Cannot <operation> '%s': <reason> [at offset %lu].
```

Always display parser `status`/offset for the INI export failure when
available. Use `supported size limit` consistently.

- **Example current output:** `Cannot export INI 'out.ini': invalid parsed DefIcons database.`
- **Example proposed output:** `Cannot export INI 'out.ini': invalid parsed DefIcons database at offset 48.`
- **Justification:** the INI utility should not silently discard a captured
  cause.
- **Source references:** [`src/deficons_export_ini.c`](../src/deficons_export_ini.c),
  lines 15-159; [`src/deficons_export_json.c`](../src/deficons_export_json.c),
  lines 99-278.
- **Implementation considerations:** adding already available parser detail
  is diagnostic work, not a schema change.
- **Approval status:** `PENDING REVIEW`.

#### MSG-037.01 - Host INI merge errors

- **Priority:** High.
- **Change classification:** Additional diagnostic information.
- **Current message:** the existing file/option/sizing/output messages; parse,
  INI import and merge calls can return without printing their detailed
  status.
- **Proposed message:**

```text
Cannot parse database '%s': %s [at offset %lu].
Cannot import type definition '%s': %s [at offset %lu].
Cannot merge type '%s': %s (detail %lu).
Cannot serialize generated database: %s.
```

The already captured reason and detail are always reported. If a helper
returns an error without a detail, omit only that unavailable field.

- **Example proposed output:** `Cannot merge type 'flac': parent type not found.`
- **Justification:** closes silent nonzero paths that are otherwise
  undiagnosable.
- **Source references:** [`src/deficons_merge_ini.c`](../src/deficons_merge_ini.c),
  lines 18-245.
- **Implementation considerations:** control-flow checks already return
  failures; add diagnostics at the failure sites.
- **Approval status:** `PENDING REVIEW`.

#### MSG-039.01 - Host JSON merge errors

- **Priority:** Medium.
- **Change classification:** Terminology; additional diagnostic information.
- **Current message:** the complete host JSON merge family, including
  compatibility, input, output, parse, import, merge and serialisation
  diagnostics.
- **Proposed message:** retain the current detailed information but:

1. use `recognition-rule escaped length` instead of `escaped length` where
   that is the measured value;
2. label merge `detail` as such unless it has a defined meaning;
3. use `incompatible operand(s)` punctuation consistently; and
4. do not add a `DefIconsCLI:` prefix to host utilities unless all host tools
   adopt it.

- **Example proposed output:** current compatibility values are preserved,
  with `recognition-rule escaped length: %lu characters (limit %lu)`.
- **Justification:** improves terminology without pretending host tools and
  production CLI have identical audiences.
- **Source references:** [`src/deficons_merge_json.c`](../src/deficons_merge_json.c),
  lines 135-586.
- **Implementation considerations:** merge detail semantics must be checked
  status by status. No JSON schema change.
- **Approval status:** `PENDING REVIEW`.

#### MSG-040.01 - Host validators

- **Priority:** Low.
- **Change classification:** Terminology.
- **Current message:**

```text
VALID: DefIcons INI v1
VALID: DefIconsType v1
Type: %s
Parent: %s
Actions: %lu
Record bytes: %lu
```

- **Proposed message:**

```text
VALID: DefIcons INI v1
VALID: DefIconsType JSON v1
Type definition: %s
Parent: %s
Recognition rules: %lu
Record bytes: %lu
```

For a root type, continue to print the validator convention `Parent: null`.

- **Example proposed output:** `Recognition rules: 4`.
- **Justification:** clarifies that `Actions` are recognition rules while
  preserving validator state and output data.
- **Source references:** [`src/deficons_validate_ini.c`](../src/deficons_validate_ini.c),
  lines 77-105; [`src/deficons_validate_json.c`](../src/deficons_validate_json.c),
  lines 8-129.
- **Implementation considerations:** output is human-readable but scripts may
  parse labels; update tests after approval.
- **Approval status:** `PENDING REVIEW`.

### 14. Usage/list details retained or changed elsewhere

`MSG-014.01` changes the human-readable `LIST` header field from `Source` to
`Database` for consistency:

```text
DefIconsCLI %s
Database: %s
```

This is a Low-priority wording change at [`src/commands.c`](../src/commands.c),
lines 525-580. It does not alter tree, verbose rows, totals or `MSG-014.02`
`LIST FLAT`.

## F. Messages recommended for retention

| ID | Reason for retention |
|---|---|
| MSG-004.01 | Length checks identify the exact field and useful limit. |
| MSG-005.01 | Unsupported-Workbench rejection is explicit and states that no operation was attempted. |
| MSG-009.01 | Unknown/ambiguous type wording is concise and actionable. |
| MSG-014.02 | Bare `LIST FLAT` output is machine-readable and must remain unchanged. |
| MSG-020.01 | The unresolved Default Tool warning names the exact path. |
| MSG-022.01 | BACKUP destination protection gives specific safety reasons. |
| MSG-030.01 | Compatibility violations contain type, opcode, offset and limit. |
| MSG-032.01 | REPLACE/BEFORE/AFTER/delete refusals explain constraints and no-output state. The initial `ERROR:` label alone is a format inconsistency, but changing it in this retained message would provide little benefit while producing fragmented duplicate diagnostics. |
| MSG-035.01 | Host utility usage accurately describes the existing syntax. |
| MSG-038.01 | Host merge success messages contain the information appropriate to each utility. |
| MSG-041.01 | INI structure is a protected export/import data format. |
| MSG-042.01 | JSON structure is a protected host data format. |
| MSG-043.01 | Progress reporting is intentionally omitted. |

Retained entries have approval status `RETAIN EXISTING`. MSG-014.02 is retained
even though MSG-014.01 receives a Low-priority human-report correction.

## G. Changes requiring separate implementation approval

| Proposal | Required functional work |
|---|---|
| MSG-007.01 | Add or retrieve DOS fault text; preserve the original IoErr value. |
| MSG-007.02 / MSG-021.01 | Change when expected fallback diagnostics are emitted. |
| MSG-010.02 | Aggregate and print affected icon/type paths after resolution failures. |
| MSG-018.02 | Render DOS fault text and guard no-change wording by verified state. |
| MSG-020.02 | Add DOS fault text without duplicating the report. |
| MSG-023.02 | Add diagnostics to the silent staging-path construction branch. |
| MSG-025.02 | Add diagnostics to the staged write/flush branch. |
| MSG-026.01 | Build a verified per-destination final rollback summary. |
| MSG-026.02 | Preserve and report exact recovery files on incomplete rollback. |
| MSG-028.03 | Defer expected missing-file diagnostics until fallback outcome is known. |
| MSG-029.01 | Emit captured staging-directory and verification errors consistently. |
| MSG-031.02 | Interpret merge detail/status fields condition by condition. |
| MSG-036.01 | Surface host parser detail already available but currently discarded. |
| MSG-037.01 | Add missing parser/import/merge diagnostics. |
| MSG-027.01 | Add the selected, verified RESTORE destinations to the final report. |
| MSG-024.01 | Move successful BACKUP reports from stderr to stdout, if approved. |
| MSG-027.01 | Move successful RESTORE reports from stderr to stdout, if approved. |

No stream change is included in wording-only implementation.

## H. Proposed implementation phases

### Phase 1 - Wording and help corrections

Apply severity, punctuation, British spelling, terminology and help
corrections that do not change control flow. Examples: MSG-001, MSG-002,
MSG-003, MSG-006 and the basic parts of MSG-020 and MSG-040.

### Phase 2 - Report formatting and consistency

Update CHECK, INFO, TEST, CLONEICON, SETICON, SETTOOL, IMPORT and DELETE report
presentation while preserving every existing value, branch and return code.
Runtime captures should be checked before final approval.

### Phase 3 - Diagnostic improvements

After separate approval, add DOS fault descriptions, capture silent path
errors, classify fallback diagnostics and produce transaction-aware restore
and mutation final states. Implement output-stream changes only as separately
accepted work.

### Phase 4 - Runtime verification

Verify:

- 80-column and narrower Shell layouts;
- redirected stdout and stderr behaviour;
- successful and failed fallback paths;
- dry-run, APPLY and SAVE reports;
- each CLONEICON/SETICON partial target combination;
- restore rollback and incomplete-rollback reports;
- host parser/merge silent-failure branches; and
- AmigaDOS fault text and original `IoErr()` preservation.

## I. Coverage and limitations

### Source inspected

Production and directly supporting source:

- [`src/main.c`](../src/main.c)
- [`src/commands.c`](../src/commands.c)
- [`src/deficons_workbench.c`](../src/deficons_workbench.c)
- [`src/deficons_backup_amiga.c`](../src/deficons_backup_amiga.c)
- [`src/deficons_import_amiga.c`](../src/deficons_import_amiga.c)
- [`src/deficons_import_args.c`](../src/deficons_import_args.c)
- [`src/deficons_backup_args.c`](../src/deficons_backup_args.c)
- [`src/icon_clone.c`](../src/icon_clone.c)
- [`src/icon_mutation.c`](../src/icon_mutation.c)
- [`src/icon_resolver_amiga.c`](../src/icon_resolver_amiga.c)
- [`src/icon_clone_amiga.c`](../src/icon_clone_amiga.c)
- parser, INI and merge status helpers referenced by displayed status text.

Host utilities:

- [`src/deficons_export_ini.c`](../src/deficons_export_ini.c)
- [`src/deficons_export_json.c`](../src/deficons_export_json.c)
- [`src/deficons_merge_ini.c`](../src/deficons_merge_ini.c)
- [`src/deficons_merge_json.c`](../src/deficons_merge_json.c)
- [`src/deficons_validate_ini.c`](../src/deficons_validate_ini.c)
- [`src/deficons_validate_json.c`](../src/deficons_validate_json.c)

### Audit verification

All 43 original audit families were checked against current output-call sites.
The audit's source conclusions remain substantially accurate. Corrections and
refinements in this proposal are:

- `LIST INHERITED` is confirmed to inspect persistent `ENVARC:Sys` state;
- `MSG-023` and `MSG-025` contain silent path-construction or staged-write
  branches;
- `IMPORT INI` and `DELETE` success claims must distinguish output creation
  from installed/active database state;
- the host INI exporter can discard a parser detail while the JSON exporter
  reports it;
- `MSG-043` has no production progress cadence; and
- the current transaction state supports file-level verification but not a
  claim that the live Workbench display was refreshed.

No new production message was discovered outside the audit families.

### Limitations

- Runtime DOS fault strings, terminal wrapping and rare rollback branches were
  not executed.
- The proposal does not add probing merely to populate a new message.
- Machine-readable INI, JSON and `LIST FLAT` consumers may require additional
  compatibility tests if their human-facing neighbouring output is changed.
- Stream changes for BACKUP and RESTORE are proposals only.
- Exact conditional lines for status-specific merge details require inspection
  during implementation.

## Approval

All proposed replacements, formatting changes and functional diagnostic
improvements remain:

```text
PENDING REVIEW
```

Retained entries are:

```text
RETAIN EXISTING
```

No implementation phase is authorised by this document.

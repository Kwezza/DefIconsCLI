# Changelog

## 1.1.0

- Fix default-icon resolution on systems whose boot volume has a custom name.
- Distinguish inaccessible icon locations from corrupt icons.

## 1.0.0

- Promote the project release identity to 1.0.0.
- Update the Amiga `$VER` identity to `DefIconsCLI 1.0 (4.12.2026)`.
- Publish the project under the MIT License.
- Accept quoted and unquoted `VERBOSE` for `LIST` and `CHECK`.
- Make plain `make` build the production executable.
- Remove the duplicate RESTORE held-original cleanup warning.
- Clarify icon-operation reports and REPLACE refusals.
- Request a verified 64 KB VBCC application stack for smaller invoking shells.
- Avoid redundant CLONEICON active writes after verified persistent lazy-ENV
  materialisation and reject corrupt materialisation as failure.
- Route explicit active ENV: database destinations through the verified
  lazy-ENV restoration transaction while preserving ordinary file destinations.
## Current development

- Add `CHECK ALL [VERBOSE|QUIET]` with independent active/persistent database
  validation, semantic comparison, associated-icon checks and bounded
  transaction-recovery reporting.
- Expose RESTORE `DRYRUN`, `APPLY` and `SAVE` while preserving legacy RESTORE.
- Fix RESTORE APPLY on lazy ENV storage by using the verified active direct-write
  transaction path, preserving persistent storage on active-only updates.

## 0.9.0

- Change the pre-release identity to 0.9.0 / Amiga `$VER` 0.9.
- Add recursive `DELETE` subtree removal while preserving leaf-only behavior
  when `RECURSIVE` is absent.
- Add `MOVE` for FIRST/LAST/BEFORE/AFTER sibling ordering and complete-subtree
  reparenting, including no-op detection and cycle protection.
- Add `RENAME` with case-insensitive duplicate checks, printable/icon-safe name
  validation, case-only spelling changes and preservation of descendants.
- Route all hierarchy mutations through the existing create-only output,
  DRYRUN, verified APPLY/SAVE transaction and rollback services.
- Reject active-only APPLY when active and persistent preference paths resolve
  to the same physical database; retain single-write SAVE alias behavior.
- Add semantic multilevel hierarchy tests and disposable WinUAE acceptance for
  recursive deletion, reparenting and rename.
- Fix MOVE/RENAME SAVE no-op handling so persistent storage is synchronized
  even when the active mutation is already satisfied.
- Reject multiple-root promotion as native-editor incompatible; MOVE ROOT is
  not exposed.
- Add `DELETEICON`, `SETTOOLTYPE` and `DELETETOOLTYPE` for dedicated icon and
  individual ToolType management. The commands reuse staged icon
  transactions, preserve unrelated DiskObject metadata and protect NewIcons
  graphical ToolTypes. DELETEICON APPLY refuses when a persistent dedicated
  icon could be reloaded into ENV.
- Make SETICON preserve the target's application ToolTypes by default while
  retaining the supplied icon's NewIcons graphical entries. USESOURCE continues
  to retain the complete supplied metadata set.
- Stabilize native ToolType KEY/VALUE arguments across ReadArgs buffer reuse and
  avoid genuine SAVE no-op rewrites after semantic verification.
- Route metadata-preserving SETICON active updates through the verified lazy-ENV
  shadow path, avoiding DOS 203 rename collisions and rollback ambiguity.
- Preserve legacy binary NewIcons attribution entries in CHECK/INFO diagnostics
  instead of reporting them as malformed application ToolTypes.

## 0.8.0

- Add direct recognition-database editing to IMPORT INI and DELETE. OUTPUT,
  DRYRUN, APPLY and SAVE are exclusive; omitted destination mode is DRYRUN.
  Direct modes use the active database, reject DATABASE with APPLY/SAVE,
  preserve create-only offline editing, and report type counts and destinations.
- Reuse the RESTORE transaction primitives for generated database installation.
  APPLY updates verified ENV preferences; SAVE transactionally updates ENVARC,
  synchronises ENV, detects prior scope divergence and retains recovery data
  when rollback cannot restore a destination.
- Report database-write success separately from DefIcons engine activation.
  No verified reload interface is used; messages state that DefIcons or the
  Amiga may require restarting.
- Fix AmigaOS 3.2 lazy-ENV direct database replacement: DOS Rename 203 caused
  APPLY/active SAVE failure and incomplete rollback. Active updates now use a
  verified shadow copy with recovery and rollback verification, while
  persistent updates retain staged Rename.
- Retry transaction cleanup and report unreleasable recovery directories as
  warning return code 5 rather than misleading committed success.
- Reject active-shadow commits when either the destination or source close
  fails, so close-time I/O errors trigger rollback instead of being reported
  as successful copies.
- Strengthen CLONEICON, SETICON and SETTOOL destination safety with Amiga
  backend `SameLock` identity checks for existing files and parent/name
  checks for absent targets. Refuse active aliases of the physical SYS
  archive and fail closed when required identity is indeterminate. Repeat
  destination classification before writing while retaining DRYRUN, REPLACE,
  backup, persistent-first SAVE and partial-SAVE behavior.
- Add shared create-only output protection for BACKUP, IMPORT and DELETE.
  Refuse logical and physical ENV/ENVARC outputs, alternative assignment
  aliases, and the installed SYS archive preferences file even when the target
  file or protected assignment is absent. Unexpected protected-parent
  inspection failures now fail closed, while genuinely missing protected roots
  do not block unrelated recovery outputs. RESTORE installation behavior is
  unchanged.
- Add read-only native `TEST <filename> [EXPECT <type>]` rule testing through
  the AmigaOS 3.2 V47 `icon.library` identification API, with DiskObject
  metadata, real-versus-default icon reporting, hierarchy context, and
  active/persistent template candidates. TEST uses only the active
  `ENV:DefIcons.prefs` hierarchy and rejects DATABASE before any access.
- Replace JSON with a versioned, line-oriented INI recognition-definition
  exchange format in the production executable.
- Add portable single-type and ordered full-database INI export with lossless
  byte-preserving operands, signed lengths, binary hex, filename patterns, and
  every recognition opcode currently supported by DefIconsCLI.
- Add strict INI import with bounded line, file, record, action, and operand
  limits; preserve existing merge, positioning, replacement, deletion,
  hierarchy, compatibility, output-protection, staging, and verification paths.
- Remove JSON parser, importer, command dispatch, and exporter objects from the
  68000 production link while retaining the preserved `JSON` branch and
  historical host reference tests.
- Add byte-for-byte round-trip coverage for all 124 archived recognition
  definitions and adapt the exhaustive merge/replacement/deletion regressions
  to INI input.
- Add the complete INI specification and AI-agent usage guide.

## 0.7.0

- Require installed `workbench.library` V47 or newer before application
  operations begin. Probe the actual library with a version-zero open, record
  Workbench, Exec and DOS versions for rejection diagnostics, and return 10
  cleanly for older or missing Workbench libraries.
- Add a process-local `UNSAFE` switch to every command. On unsupported
  installations it writes a prominent stderr warning that execution may
  crash or reset the Amiga, then continues without weakening argument,
  icon.library API, database/JSON, destination, alias, overwrite, staging,
  verification, rollback, DRYRUN, APPLY, SAVE or REPLACE protections.
- Add host coverage for missing libraries, V40/V44/V45/V46/V47 and simulated
  V48, override behavior, stderr-only diagnostics, command-family acceptance
  and the independent icon.library v44 mutation requirement.
- Add read-only `CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` validation
  of the production-parsed database, hierarchy, persistent default icons,
  inheritance/fallback resolution, DiskObject metadata, ToolTypes and Default
  Tools.
- Reuse the resolver's `OWN`, `INHERITED`, `FALLBACK`, `MISSING` and `ERROR`
  policy; treat inheritance as normal and deduplicate shared icon and Default
  Tool inspections.
- Report case-insensitive ambiguous names and AmigaOS 3.2 editor-compatibility
  operands while keeping successful parsing authoritative for structural
  checks.
- Add conservative Default Tool existence checks for assign/absolute paths and
  `UNVERIFIED` classification for bare command names or inaccessible paths.
- Keep CHECK non-mutating and deliberately exclude orphaned icon scanning,
  repair, preference/icon writes, Tool launching and Workbench refresh.
- Add host validation for direct, inherited, deep-inherited, fallback, missing,
  corrupt, shared, Default Tool, ToolTypes, selected-type, verbose,
  malformed-data and cache behavior.
- Extend `DATABASE=<path>` consistently to `LIST`, every LIST mode, and
  `INFO`, using the shared exact-path loader with no fallback. Keep `LIST FLAT`
  name-only and retain installed-database selection for mutation commands.
- Add alternative-database regressions for added, deleted, and replaced
  recognition definitions and explicit-path no-fallback behavior.

## 0.6.0

- Add explicit offline `IMPORT JSON ... REPLACE ...` replacement of an
  existing recognition definition without moving, renaming, or rebuilding its
  hierarchy.
- Preserve exact stored type spelling, parent, generation, sibling position,
  descendants, hierarchy transitions, and every unrelated raw recognition
  record. Support shorter, equal-length, longer, leaf, parent, and root
  replacement records.
- Reject nonexistent and ambiguous targets, parent mismatches, duplicate
  REPLACE switches, values on REPLACE, and combinations with FIRST/LAST/
  BEFORE/AFTER. Ordinary IMPORT JSON remains a duplicate-refusing insertion.
- Validate the resulting database rather than requiring an editor-compatible
  source, allowing REPLACE and DELETE to repair a targeted incompatible rule
  while still refusing any incompatibility left in the output.
- Add equivalent `REPLACE` support to the Windows merge utility and host
  regressions for FLAC byte-identical restoration, parent restoration,
  name-case retention, length changes, root types and compatibility repair.
- Add Priority 4 format and root-selection regressions: byte-signature
  classification for all retained icon fixtures, raw extended-artwork checks
  in the native icon harness, and shared injectable database fallback ordering.

## 0.5.1

- Add `FIRST`, `LAST`, `BEFORE=<type>`, and `AFTER=<type>` placement controls
  to offline `IMPORT JSON`; omitted placement remains byte-identical to LAST.
- Resolve BEFORE/AFTER only among immediate children of the imported type's
  parent and keep complete descendant subtrees together.
- Verify requested sibling position, raw records, original parent relationships,
  and relative order before committing staged output.
- Extend production argument validation, the host merge utility, and regression
  coverage for positioning, subtree boundaries, rejected references, equivalent
  insertion boundaries, and import/delete round trips.

## 0.5.0

- Add offline `DELETE TYPE=<name>` for leaf definitions, preserving remaining
  recognition records, hierarchy, and order through shared serialization.
- Reuse IMPORT JSON's protected-output checks and staged write/verify workflow;
  never overwrite outputs or modify installed preferences and default icons.
- Reject parent, missing, ambiguous, and empty-result deletions; guard output
  with the AmigaOS 3.2 DefaultIcons editor compatibility policy.
- Add host regression coverage for hierarchy edge cases and byte-identical
  FLAC import/delete/reimport round trips.

## 0.4.0

- Add `SETICON` with DRYRUN/APPLY/SAVE, explicit REPLACE, PRESERVETOOL, and
  USESOURCE policies for complete user-supplied `.info` files.
- Add `SETTOOL` to change only the Default Tool, creating a dedicated icon
  for inherited types rather than modifying an ancestor.
- Add icon.library staging and verification, unique verified backups,
  replacement rollback, ENV/ENVARC alias refusal, and explicit partial SAVE
  reporting while preserving CLONEICON's no-overwrite contract.
- Require icon.library v44 or newer for mutation and preserve old icon images
  with `ICONPUTA_PreserveOldIconImages`.
- Add host mutation-policy tests and expand the disposable Amiga harness to
  verify inheritance, metadata, source immutability, replacement, backups,
  APPLY, SAVE, and USESOURCE.
- Investigate current real-Amiga ENV/ENVARC behavior with unique scratch files;
  archive reads did not materialize in ENV and the two scopes behaved
  independently. No production icon or preference was changed.
- Add an experimental host-side `DefIconsType` JSON validator that strictly
  reconstructs individual binary type records in memory without merging or
  writing preferences, including exact-record regression coverage for all 124
  archived types and malformed-input tests.

## 0.3.0

- Add `CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]`, defaulting to a read-only
  DRYRUN.
- Resolve the nearest usable parsed ancestor or the existing generic fallback
  and create a dedicated icon named for the requested type.
- Add guarded binary-copy staging, full byte verification, alias checks, and
  refusal of any existing active or persistent destination.
- Preserve the entire `.info` file contents without icon reconstruction;
  document that filesystem metadata is not copied.
- Report APPLY/SAVE stages independently and return an error for partial SAVE.
- Add host tests for clone planning, exact bytes, inherited/fallback sources,
  existing destinations, aliases, and partial operations.
- Add an internal roots-aware clone entry point for the Amiga harness while
  keeping production CLI destinations fixed to `ENV:Sys` and `ENVARC:Sys`.
- Exercise DRYRUN, APPLY, SAVE, exact bytes, icon.library metadata, and
  existing-destination refusal against disposable roots on real 68040 AmigaOS
  3.2 hardware.
- Extend the Amiga smoke script with a real inherited-type DRYRUN and
  conflicting-mode validation.
- Record the v0.2.1 hardware compatibility baseline and direct Amigent
  file-transfer workflow for the current real-Amiga target.

## 0.2.1

- Make `ENVARC:Sys` the primary persistent icon inventory; `LIST ICONS` no
  longer probes every active icon through `ENV:`.
- Define `LIST INHERITED` by persistent ownership, not active materialisation.
- Report logical and physical paths separately and label active state as
  uninspected in archive-first listings.
- Compare active/persistent icon associations by selected source type,
  resolution status, Workbench icon type, and Default Tool, ignoring storage
  path and scope; do not claim file-content equivalence.
- Preserve `INFO` as an explicit active inspection, documenting potential
  on-demand RAM materialisation.
- Fix `INFO TYPE=<name>` argument lifetime when invoked from an AmigaDOS
  script.
- Add host regression coverage for archive-first listing, association
  comparison, and logical/physical path reporting.
- Validate the rebuilt 68000 binary on the AmigaOS 3.2 emulator (historical;
  separate from the real-hardware record in `docs/PROJECT_STATUS.md`).

## 0.2.0

- Add read-only `INFO TYPE=<name>` hierarchy and icon inspection.
- Add scope-separated active (`ENV:Sys`) and persistent (`ENVARC:Sys`)
  resolution through the parsed parent hierarchy.
- Read icon type and Default Tool with `icon.library`; distinguish own,
  inherited, fallback, missing, and error results.
- Add `LIST ICONS` and `LIST INHERITED`, with cached per-scope icon probes.
- Add host-side resolver fixtures and expand the Amiga smoke-test script.
- Fall back to the saved database and icon directory when `ENV:` or `ENVARC:`
  is unavailable, and label persistent fallback results explicitly.
- Verify all 11 Amiga smoke tests using the saved snapshot when the active
  environment assign was unavailable.
- Document that filesystem results do not prove Workbench's cached icon.
- Preserve the v0.1.0 listing commands and parser validation.

## 0.1.0

- Add a standalone, read-only `LIST` command with tree, flat, and verbose
  output.
- Add bounded DefIcons hunk parsing and host-side fixture tests.
- Document supported input framing and current compatibility limits.

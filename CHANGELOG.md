# Changelog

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

# Command reference audit report

## Baseline

- Reviewed worktree commit:
  `6e893f566ea95eb6662a0ae5769a33324cec22c9`.
- The worktree was clean before the documentation edits.
- Production executable reviewed: `build/DefIconsCLI`, version 0.9.0, stock
  68000 target, 207,200 bytes.
- SHA-256:
  `B22DEF4F036B6AB3297323BF0CDD262713C3644A3E0E14E465BE9AB1F9384210`.
- The primary authority was the production argument template, command
  dispatch, command implementations and relevant tests in `src/`. Existing
  acceptance reports were supporting evidence.

## Audit result

- Reviewed all 19 public primary commands and 24 documented command forms.
- No missing public production command was found.
- No internal test or fault-injection utility was added to the public
  reference.
- Corrected syntax presentation for positional `TEST EXPECT`, detailed
  `CHECK VERBOSE` and the command-specific use of `VERBOSE`/`QUIET`.
- Replaced general destination statements with a command-family mode matrix.
- Clarified the RESTORE exception: omitted mode is the historical installed
  persistent-and-active restore, while explicit `DATABASE` selects one
  independent destination for every accepted mode.
- Clarified that hierarchy `DATABASE` never selects an in-place direct edit
  target, while RESTORE `DATABASE` is a destination.
- Corrected and expanded SETICON preservation details: supplied artwork and
  graphical metadata, scope-local Default Tool/application ToolType
  preservation, and complete source metadata only with `USESOURCE`.
- Documented ToolType value, flag, enable, disable, deletion, quoting, key and
  length rules, duplicate refusal and protected NewIcons metadata.
- Corrected backup/restoration descriptions for exact icon-byte preservation,
  inherited source attribution, replacement authorisation and validation.
- Expanded safety text for lazy ENV handling, requester suppression,
  persistent-first transactions, recovery artifacts, rollback limitations and
  the absence of a power-loss atomicity guarantee.
- Clarified that CHECK ALL's `DBK`/`DIC` findings include recovery, stage, held
  and transaction-directory evidence, while orphan inventory, automatic
  repair and automatic cleanup are intentionally excluded.
- Corrected runtime wording: native tests established immediate activation for
  representative changes and reboot persistence, but no universal reload
  interface is guaranteed.
- Added read-only, dry-run, offline reconstruction, backup, restore, icon,
  ToolType and recognition examples.
- Final-release refinements explicitly warn that mode-less RESTORE mutates
  installed preferences; explain database SAVE's session-only persistence and
  physical-alias APPLY refusal; distinguish completed CHECK ALL execution
  from RC 10 configuration findings; classify bare/relative Default Tools as
  unverified; separate icon mutation baselines by command; and identify
  example paths/types as illustrative.

## Source consistency and product findings

- Relevant source surfaces reviewed:
  `src/main.c`, `src/deficons_workbench.h`,
  `src/deficons_import_args.c`, `src/deficons_backup_amiga.c`,
  `src/icon_mutation.c`, `src/icon_tooltypes.c`,
  `src/deficons_requester.c`, `src/commands.c` and their public interfaces.
- The argument parser, dispatch and documented syntax agree after this audit.
- No genuine production defect was found.
- No significant help-text inconsistency was found. Help output is intentionally
  terse where the command reference now provides mode-specific detail.

## Verification

- Production executable identity, size and SHA-256 were recorded.
- The full host regression command `make test` completed successfully. It
  covered parser, hierarchy, backup/restore, CHECK, requester protection, icon
  mutation and ToolType behaviour.
- Prior native WinUAE and physical A600 acceptance evidence was reviewed for
  activation, lazy ENV, rollback, requester and persistence behaviour. Native
  acceptance was not rerun because this was a documentation audit.

## Readiness

`COMMAND REFERENCE AUDIT COMPLETE`

`docs/CommandList.md` now documents every public production command and
variant, command-specific defaults and destinations, safety constraints,
metadata policies, practical examples and return codes. It is ready for final
release preparation.

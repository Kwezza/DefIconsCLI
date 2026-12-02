# DefIcons leaf-entry deletion

**Historical design context:** This describes the JSON-era deletion workflow
and its then-current compatibility checks. Current production exchange uses
INI; see [project status](PROJECT_STATUS.md) and production source for the
implemented behavior.

## Scope and command

`DELETE` removes exactly one existing leaf recognition definition and writes
the result to an offline file or directly to installed preferences:

```text
DefIconsCLI DELETE TYPE=<name> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> DATABASE=<source-prefs-file> OUTPUT=<new-prefs-file>
DefIconsCLI DELETE TYPE=<name> DRYRUN
DefIconsCLI DELETE TYPE=<name> APPLY
DefIconsCLI DELETE TYPE=<name> SAVE
```

Offline OUTPUT without `DATABASE` searches `ENV:`, `ENVARC:`, then the SYS
archive. Direct DRYRUN/APPLY/SAVE use the active
`ENV:DefIcons.prefs`; DATABASE is valid with OUTPUT or DRYRUN only.
Type lookup is ASCII case-insensitive and rejects case-only ambiguity.
Duplicate keywords, missing or empty required values, and all unrelated
options are rejected.

Only leaf entries are supported. A parent cannot be deleted, descendants are
never recursively removed or promoted, nonexistent names fail, and deleting
the sole remaining type is refused. The existing parser and serializer are
not used as evidence that an empty database is valid; refusing that result
keeps this initial command within the accepted nonempty database model.

DRYRUN does not write. APPLY and SAVE reuse the RESTORE staged transaction
infrastructure. No mode deletes an associated default icon, loads
`icon.library`, changes Default Tools or ToolTypes, or establishes runtime
activation.

## Hierarchy and raw records

The merge module now owns both insertion and deletion and shares its
`transition_size_for_next` / `append_transitions` hierarchy reconstruction.
Deletion copies the ordered type metadata except the selected leaf, adjusts
remaining parent indexes, recomputes child flags, and regenerates the
depth-first hierarchy transitions. It copies each retained parser-owned raw
recognition record without decoding or rebuilding its operands.

The serializer recalculates hunk lengths, type-list termination, and padding.
The output is reparsed before being accepted. Validation requires exactly one
fewer type, absence of the requested name, the original relative order, every
remaining raw record byte-for-byte, and every remaining parent relationship
to match.

The existing AmigaOS 3.2 DefaultIcons editor compatibility guard scans the
source before any output is created. Structural validation, serialization, and
reparsing complete before the shared output writer is called.

## Output safety

Offline DELETE reuses the shared BACKUP/IMPORT create-only output validator and staged
writer. It refuses existing outputs, source aliases, all logical `ENV:` and
`ENVARC:` filenames, exact physical aliases of those protected parents, and
the known installed `deficons.prefs` location in the SYS archive parent. It
distinguishes genuinely missing protected roots from unexpected inspection
errors and fails closed for the latter. It creates a private temporary directory beside
the destination, writes and verifies the bytes, renames to the absent final
path, verifies the committed file, and removes temporary files on failure.
No write is attempted until input, compatibility, target, hierarchy,
serialization, and reparsing validations pass.

Direct APPLY protects ENV with stage, verification, original retention and
rollback. SAVE applies the same transaction to ENVARC and ENV, reports
pre-existing active/persistent divergence, and retains recovery files when
rollback fails. ENV/ENVARC aliases are collapsed to one physical update.
The rename is same-volume, but classic AmigaDOS does not promise
filesystem-wide atomicity against concurrent writers. DELETE never writes
an offline OUTPUT into system assignments; APPLY and SAVE are explicit direct
installation modes.

## Delete/reimport correction workflow

`tests/fixtures/flac-corrected.json` is a valid, deliberate FLAC recognition
change: its `MATCH` signature is tested at byte offset 10 to represent a
fixed-header variant. `rawOperandsHex`, `offset`, `length`, and `bytesHex`
agree. A correction workflow is:

1. Import the original FLAC fixture and export the imported rule.
2. Delete `flac` into another new database.
3. Import the corrected fixture and export the resulting rule.
4. Compare the exported rule operands and all unrelated definitions.

`IMPORT JSON` defaults to the last-child position. When preserving the
definition's previous sibling position matters, supply FIRST, LAST, BEFORE or
AFTER explicitly. The workflow does not automatically discover a deleted
definition's former position.

## Host regression coverage

`make test-merge` verifies middle/first/last sibling deletion, an only-child
deletion, a deep leaf followed by a multi-level ascent, a root-level leaf,
ASCII-case-insensitive lookup, and rejection of a parent, missing name,
case-only ambiguity, and empty-result deletion. Each success reparses and
checks the preserved tree and raw records.

The archived database's FLAC workflow is also checked:

- Original: 2,752 bytes, 124 types.
- Imported: 2,776 bytes, 125 types.
- Import/delete: byte-for-byte equal to the original input.
- Import/delete/reimport: byte-for-byte equal to the original imported output.

## Limits

This command does not recursively delete, edit recognition rules, rename
types, reorder siblings, or remove associated icon files. Output destination
creation is never an install or activation operation.

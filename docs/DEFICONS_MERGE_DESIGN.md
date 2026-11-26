# DefIcons offline merge design

**Historical design context:** The JSON commands, type boundary and
validation evidence describe an earlier implementation. Production now uses
INI; consult [project status](PROJECT_STATUS.md) and production source for
the current merge architecture and verification.

## Status and scope

The merge engine inserts one validated portable `DefIconsType` at a selected
direct-child boundary under an existing named parent. It is linked into the production 68000
executable as `IMPORT JSON`, which writes a separate offline output database.
The same module also provides validated leaf-only deletion for the offline
`DELETE` command and direct record replacement for `IMPORT JSON ... REPLACE`.
None of these operations activates or edits installed preferences.

The Windows utility is intentionally limited to an explicitly named input,
JSON definition, and output database:

```text
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE --overwrite
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE BEFORE=wav
build\deficons_merge_json.exe INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE REPLACE
```

The production command is intentionally stricter and has no overwrite option:

```text
DefIconsCLI IMPORT JSON FILE=TYPE_JSON OUTPUT=NEW_DATABASE
DefIconsCLI IMPORT JSON FILE=TYPE_JSON DATABASE=INPUT_DATABASE OUTPUT=NEW_DATABASE
DefIconsCLI IMPORT JSON FILE=TYPE_JSON FIRST OUTPUT=NEW_DATABASE
DefIconsCLI IMPORT JSON FILE=TYPE_JSON BEFORE=wav OUTPUT=NEW_DATABASE
DefIconsCLI IMPORT JSON FILE=TYPE_JSON REPLACE OUTPUT=NEW_DATABASE
```

## Merge architecture

`deficons_merge_insert_type` accepts an owned, parser-validated
`DeficonsDatabase` and an importer-validated `DeficonsJsonImportType`. The
merge layer:

1. Revalidates the destination through the existing serializer contract.
2. Revalidates the reconstructed imported record by parsing a temporary
   single-type database with the authoritative parser.
3. Resolves the named parent and checks case-insensitive name collisions.
4. Resolves one insertion boundary for FIRST, LAST, BEFORE, or AFTER.
5. Constructs ordered type metadata containing the inserted type.
6. Copies every original raw record without decoding it.
7. Regenerates hierarchy transitions from the resulting parent relationships.
8. Reconstructs and serializes the hunk.
9. Re-parses the serialized output and compares every original record and
   parent relationship.

JSON syntax and action validation remain owned by `deficons_json_import`.
Binary framing and action boundaries remain owned by `deficons_parser`.
Hunk writing remains owned by `deficons_serializer`; the merge module does
not contain another hunk writer.

## Direct replacement

`deficons_merge_replace_type` resolves the imported name with the same ASCII
case-insensitive policy, rejects ambiguous matches and requires the imported
parent to match the existing parent. Root definitions are represented by a
missing/null parent. The stored name spelling remains authoritative.

The imported record's validated action stream is copied after the stored
name bytes. Every type descriptor, generation and hierarchy transition is
retained in place. Shorter and longer records rebuild later payload offsets
and hunk padding without changing any transition byte. The serialized result
is reparsed and checked for exact count, names, parents, generations, sibling
order, transitions, replacement action bytes and unrelated raw records.

REPLACE is not an insertion, upsert, rename or move. It supports parents with
descendants but does not evaluate or rewrite descendant rules. Changing a
parent's rule can still affect descendant recognition at runtime.

## Compatibility repair

Ordinary insertion retains the source-database editor compatibility guard.
For replacement and deletion, the source must remain structurally valid but
need not pass the editor compatibility policy before editing. The replacement
JSON and final serialized database must pass it. This permits removal or
replacement of the incompatible target while refusing any unrelated
incompatible operand that remains in the result. Read-only parsing and export
remain independent of this write policy.

## Parent resolution and limits

Lookup uses the existing ASCII case-insensitive name policy from
`icon_resolver_name_equal`. The parent must match exactly one existing type.
No ancestor or missing parent is synthesized. A parent name matching multiple
case variants is ambiguous.

The imported name is checked against every existing type with the same
comparison, so case-only duplicates are refused. Self-parenting, a null parent,
an empty or malformed imported record, invalid destination state, and
insertion beyond the supported 512-type or 128-generation limits are errors.
The complete serialized database must remain within 128 KiB.

## Child insertion boundaries

The existing type array is in depth-first source order. The parent's subtree
ends immediately before the first following type whose generation is no
greater than the parent's generation. FIRST inserts immediately after the
parent, LAST at the end of that subtree, BEFORE immediately at the reference
index, and AFTER at the end of the reference sibling's complete subtree.
For a childless parent, FIRST and LAST use the same boundary.

BEFORE and AFTER references are resolved by ASCII case-insensitive name
matching. They must match uniquely and be direct children of the imported
definition's parent. A deeper descendant, another parent's child, the parent
itself, and the imported type are rejected rather than falling back to LAST.

Examples handled include a childless parent, a one-child parent, first,
middle and last siblings, nested subtree boundaries, several levels of
descendants, root-level parents, and databases with multiple roots.

## Hierarchy transitions

Transitions are generated from the complete resulting `parent_index` tree.
After record `i`, a next type whose parent is `i` receives
`TYPE_DOWN_LEVEL`. Otherwise, `TYPE_UP_LEVEL` is emitted until the parser's
current open parent equals the next type's parent. At the end, remaining open
parents are closed before the terminating zero byte.

This canonical generation preserves the logical tree and prevents underflow,
duplicate closes, or a blind append to the final record. Unaffected transition
bytes remain unchanged when canonical form matches the accepted original.

For the archived FLAC case, the original final `sound` descendant, `wav`, had
one upward transition (`02`) which returned from `sound` to the root before
`picture`. The merge removes that byte from `wav`, inserts the FLAC record,
and emits the same `02` after `flac`. All other original hierarchy-transition
sequences are unchanged.

## Raw record preservation

The merge result owns a new contiguous database representation. Each original
record is copied from name through `ACT_END` without conversion. Offsets are
rebuilt because insertion changes file positions; recognition operands and
raw record bytes are never normalized.

Before returning, the engine parses the new bytes and walks all original
types in relative order. It verifies each original name, parent name, and raw
record. It verifies the inserted record, resulting parent and immediate
previous/next siblings separately, along with the resulting count.
The host tests independently compare exported recognition actions while
ignoring only source-specific binary offsets.

## Hunk reconstruction and validation

The existing serializer copies the preserved hunk prefix and reconstructs the
payload from record descriptors. It recalculates both hunk longword counts,
emits the final type-list zero and four-byte-aligned padding, and emits
`HUNK_END`. The merge output is parsed again by `deficons_parse_database`.

The FLAC fixture produces a 2,776-byte database from the 2,752-byte input.
Its 24-byte type record is:

```text
666C61630001000004664C61430705233F2E666C61630000
```

The output contains 125 types and has SHA-256:

```text
18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359
```

## Output safety

The host utility refuses output aliases of either input, existing output
without `--overwrite`, and Amiga `ENV:`/`ENVARC:` destination spellings. It
reads and validates both inputs before creating output. Merge and export
failures do not create the requested output.

Bytes are written to a uniquely named temporary file in the output directory,
flushed, committed, and closed before a same-volume rename. On Windows,
`MOVEFILE_REPLACE_EXISTING` is used only with `--overwrite`; a non-overwrite
rename cannot replace a file created concurrently. Temporary output is
removed on failure. The utility writes no icon files.

## Validation and tests

`make test-merge` covers:

- The real 124-type database and real FLAC definition.
- Exact 24-byte FLAC reconstruction and direct-child placement.
- All 124 original names, parent relationships, relative order, and records.
- Empty, single-child, multi-child, nested, deep-ascent, root-level, and
  multi-root hierarchies.
- Missing and ambiguous parents, case-only duplicates, self-parenting,
  malformed imported records, maximum depth, maximum type count, and maximum
  database size.
- Serializer/reparser validity, hunk size and alignment.
- Existing-output refusal, overwrite, input alias refusal, `ENV:` refusal,
  duplicate merge refusal, and no output on failure.
- FIRST/LAST/BEFORE/AFTER, case-insensitive references, subtree-aware AFTER,
  foreign/deeper/self/parent/ambiguous/missing references, and equivalent
  insertion boundaries.
- Positioned FLAC import/delete round trips that recreate the original source
  bytes exactly.
- Full original and merged JSON comparison and an actual generated summary.

The existing suite continues to prove the no-merge serializer remains a
byte-identical 2,752-byte round trip. The importer, merger and serializer are
cross-compiled for VBCC 68000 and linked into the production executable.
`tests/test_import_args.c` covers required, empty, forbidden and repeated
IMPORT JSON arguments.

## Real-Amiga production validation

On 19 November 2026 the 2,776-byte output was uploaded to the fresh directory
`RAM:DefIconsMergeTest/` on the Amiga at `192.168.0.86`. It was downloaded and
matched the Windows SHA-256 exactly. The production 68000 `DefIconsCLI`
executable parsed the explicit database and exported 125 types with return
code 0.

The PC and Amiga merged JSON documents were both 108,732 bytes with SHA-256:

```text
31242449fa84b503be161248e6385d7fb2d9fbefb68b61cba1a664ede62aa960
```

They were byte-for-byte identical. The 2026 production integration additionally
ran on `192.168.0.86` in `RAM:DefIconsImportTest20261119/`:

- The 68000 executable performed the complete `IMPORT JSON` operation with
  return code 0.
- Explicit `DATABASE` and normal `ENV:` selection each produced 2,776 bytes
  with SHA-256
  `18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
- Both were byte-identical to the Windows reference.
- The source database remained 2,752 bytes with its original SHA-256, and the
  JSON fixture remained 644 bytes with its original SHA-256.
- Re-importing FLAC failed with a duplicate-type diagnostic and created no
  output. Existing output and source/JSON aliases were refused. A physical
  `ENV:` assignment alias was refused.

The production parser exported the explicit result as 108,732 JSON bytes. The
Amiga JSON was byte-identical to the host reference with SHA-256
`31242449fa84b503be161248e6385d7fb2d9fbefb68b61cba1a664ede62aa960`.
The acceptance text's abbreviated expected value omits two hexadecimal digits.

The final generated preferences file remains at
`RAM:DefIconsImportTest20261119/merged-final.prefs`. Manual Default Icons
Preferences validation is not automated or claimed.

## Limitations and future work

Index-based placement, moving existing types, and parent
creation are unsupported. Insertion positioning is command-line state and is
not part of the portable type JSON schema. Root-level imported definitions
remain unsupported. Deletion is leaf-only and does not remove default icon
files.

Production output commit uses a private sibling directory and same-volume
rename into an absent destination. Classic AmigaDOS does not provide an
exclusive `Open(MODE_NEWFILE)` primitive for the final name, and concurrent
filesystem-wide atomicity is not guaranteed. Activation and installed
preferences editing remain intentionally unsupported.

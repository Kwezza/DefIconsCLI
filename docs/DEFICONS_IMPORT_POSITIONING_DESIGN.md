# DefIcons import positioning

**Historical design context:** The positioning rules and results here use
the v0.5.1 JSON implementation. Current production uses INI with OUTPUT/DRYRUN/APPLY/SAVE; consult
[project status](PROJECT_STATUS.md) and production source for current syntax
and validation.

## Status and command syntax

Version 0.5.1 extends offline `IMPORT JSON` with four mutually exclusive
insertion modes:

```text
DefIconsCLI IMPORT JSON FILE=type.json OUTPUT=result.prefs
DefIconsCLI IMPORT JSON FILE=type.json LAST OUTPUT=result.prefs
DefIconsCLI IMPORT JSON FILE=type.json FIRST OUTPUT=result.prefs
DefIconsCLI IMPORT JSON FILE=type.json BEFORE=wav OUTPUT=result.prefs
DefIconsCLI IMPORT JSON FILE=type.json AFTER=wav OUTPUT=result.prefs
```

`DATABASE=<prefs-file>` remains optional in every form. An omitted mode means
LAST, preserving the previous command behavior and output bytes.

The Windows host utility accepts the same spelling as optional arguments after
its input, JSON and output paths:

```text
deficons_merge_json.exe input.prefs type.json result.prefs
deficons_merge_json.exe input.prefs type.json result.prefs FIRST
deficons_merge_json.exe input.prefs type.json result.prefs BEFORE=wav
deficons_merge_json.exe input.prefs type.json result.prefs AFTER=wav
```

## Parent and reference semantics

The `parent` in the portable JSON definition remains authoritative. Positioning
does not move the definition to another parent and does not create a missing
parent.

FIRST inserts immediately after the parent. LAST inserts at the end of the
parent's complete depth-first subtree. For a parent with no children, FIRST and
LAST resolve to the same boundary.

BEFORE inserts immediately before an existing reference sibling. AFTER inserts
after that sibling's complete descendant subtree. For example, after `module`
below inserts after `xm`, not between `module` and its existing child:

```text
sound
  mp3
  module
    mod
    med
    xm
  new-type
  wav
```

BEFORE and AFTER use ASCII case-insensitive name matching. The reference must
match exactly one type and be an immediate child of the imported definition's
parent. Missing or ambiguous names, a child from another parent, a deeper
descendant, the parent itself, and the imported type are rejected. The command
does not fall back to LAST.

## Verification and output safety

The merge module resolves one flat-array insertion boundary from parser-owned
parent indexes and generation metadata. It then reconstructs the hierarchy
from resulting parent relationships, preserving each original raw recognition
record and relative type order.

Before returning a result, the module reparses the serialized candidate and
verifies:

- Exactly one type was added.
- The imported raw record is exact and occurs under the requested parent.
- Every original name, raw record and parent relationship is preserved.
- The imported definition has the expected immediate previous and next sibling.
- Existing descendant subtrees remain contiguous.

All modes retain the existing offline path protections. They never overwrite an
existing output or modify either input. Positioning also applies to direct
APPLY/SAVE edits, after which the generated database is staged and
transactionally installed. Direct modes never modify default icons. Protected, aliased and existing
destinations fail before the shared staged writer is called. The validator is
shared with BACKUP and DELETE: ENV/ENVARC protect their entire logical and
matched physical roots, while the SYS archive protects only
`deficons.prefs`. Missing protected roots are distinguished from unexpected
inspection failures; the latter fail closed.

Omitting OUTPUT defaults to DRYRUN. OUTPUT, DRYRUN, APPLY and SAVE are
mutually exclusive. DATABASE may select an offline or DRYRUN source, but
direct APPLY and SAVE always use `ENV:DefIcons.prefs`. SAVE updates
`ENVARC:DefIcons.prefs` first, synchronises ENV, and reports prior divergence.
Successful writes do not prove runtime activation; no verified reload API is
currently used.

## Delete/reimport correction workflow

To correct an existing definition without changing its location:

1. Export or retain the definition's portable JSON.
2. Record its parent and neighboring immediate siblings.
3. Delete the leaf into a separate database.
4. Import the corrected definition with BEFORE its old next sibling or AFTER
   its old previous sibling.
5. For a former first, last or only child, use FIRST, LAST or either mode for an
   only child as appropriate.

Position preservation is explicit; DefIconsCLI does not retain or rediscover a
deleted definition's former position. Ordering controls database hierarchy
order and do not, by themselves, establish runtime precedence for overlapping
recognition rules.

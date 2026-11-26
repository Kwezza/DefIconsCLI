# DefIcons offline recognition replacement

**Historical design context:** This records JSON-era replacement design and
evidence. Production now uses INI; see [project status](PROJECT_STATUS.md)
and production source for current syntax and behavior.

## Scope

`IMPORT JSON ... REPLACE` substitutes the recognition action data of one
existing type into a newly created preferences file. It is not a rename, move,
upsert, icon replacement, installation, or activation operation.

```text
DefIconsCLI IMPORT JSON FILE=corrected.json REPLACE OUTPUT=result.prefs
DefIconsCLI IMPORT JSON FILE=corrected.json REPLACE DATABASE=input.prefs OUTPUT=result.prefs
deficons_merge_json.exe input.prefs corrected.json result.prefs REPLACE
```

REPLACE is mutually exclusive with FIRST, LAST, BEFORE and AFTER.

## Resolution and ownership

The portable importer remains the only recognition-rule parser. The merge
engine validates the imported record, resolves its type name uniquely with the
existing ASCII case-insensitive policy, and requires its parent to match the
existing parent. A missing JSON parent is valid only for a root definition.

The database's exact stored type name, parent, generation, hierarchy position,
children and descendants are authoritative. When capitalization differs, the
stored spelling is retained and reported. The imported action stream begins
after the imported name and is appended after the stored name bytes.

## Framing preservation

REPLACE copies every parser-owned hierarchy transition unchanged. It updates
the selected record descriptor, rebuilds following payload offsets, recalculates
longword padding and hunk sizes, and serializes through the existing serializer.
This supports equal, shorter and longer records without treating replacement as
DELETE followed by IMPORT.

Before output is returned, the candidate is reparsed and checked for:

- Unchanged type count, names, parents, generations and order.
- Unchanged immediate and deep descendant relationships.
- Byte-identical hierarchy transitions.
- Byte-identical unrelated recognition records.
- Exact imported replacement actions.
- Valid framing, padding, termination and editor compatibility.

An identical exported definition is expected to produce byte-identical output
for the known lossless fixture.

## Repair policy

The selected source database must be structurally valid. REPLACE checks the
replacement record and the complete candidate against the AmigaOS 3.2 editor
compatibility guard, but it does not reject an incompatible source operand
before editing. This allows the targeted operand to be repaired. An
incompatible operand elsewhere in the result is still rejected. DELETE uses
the same resulting-database policy for the leaf being removed.

This guard is an editor-safety policy, not a DefIcons binary format limit.

## Output safety and icons

REPLACE reuses protected-output and staged-write behavior. Inputs are never
modified; existing, aliased, ENV:/ENVARC:, and installed-preference outputs are
rejected; and no icon file or `icon.library` operation is performed. The
generated output is structurally and semantically verified before and after the
same-volume rename.

Changing a parent's recognition rule can affect runtime recognition of its
descendants, even though their records and hierarchy are preserved. REPLACE
does not evaluate or rewrite descendant rules.

## Verification

Host coverage includes identical, shorter, longer, leaf, parent, root and
case-insensitive replacements; FLAC correction/restoration; parent correction/
restoration; hierarchy and raw-record preservation; missing, ambiguous and
parent-mismatched targets; positioning conflicts; and compatibility repair.
Native WinUAE/editor execution must be recorded separately when available.

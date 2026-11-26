# DefIcons lossless serializer design

**Historical design context:** This records the serializer's earlier
JSON-based use and editing boundary. Production now uses INI alongside
offline editing and separate RESTORE; consult
[project status](PROJECT_STATUS.md) and production source for current scope.

## Status and scope

The serializer is a production-linked foundation for offline DefIcons
database writing. `IMPORT JSON` and `DELETE` use it to create a new database;
it exposes no installed-preference operation and must not be used to activate
a live preferences database.

Its current purpose is to prove that a parsed database can be reconstructed
byte-for-byte. The archived fixture is reproduced as the same 2,752 bytes
with SHA-256 `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.

## Architecture

`deficons_parse_database` produces an owned `DeficonsDatabase`. The older
`deficons_parse` API remains available for production read-only commands and
returns only the detached `DeficonType` array.

`DeficonsDatabase` owns:

- A copy of the complete validated input buffer.
- The ordered `DeficonType` array.
- One `DeficonsRawRecord` descriptor per type.
- Hunk field locations, payload location and size, and hunk kind.

Each `DeficonsRawRecord` has a payload-relative offset, the raw type record
size, and a separate hierarchy-transition size. A type record contains the
NUL-terminated name, action bytes, and the `ACT_END` byte. Transition bytes are
the zero, one, or multiple `TYPE_DOWN_LEVEL`/`TYPE_UP_LEVEL` controls after
that record. The final type-list terminator is generated separately.

Call `deficons_free_database` exactly once when finished. Parsed type arrays
detached by `deficons_parse` continue to use `deficons_free_types`. Database
buffers must not be borrowed or freed independently.

## Raw-action preservation

Action decoding is deliberately separate from serialization. Parsing validates
the known operand boundaries for:

- `ACT_MATCH`
- `ACT_SEARCH`
- `ACT_SEARCHSKIPSPACES`
- `ACT_FILESIZE`
- `ACT_NAMEPATTERN`
- `ACT_PROTECTION`
- `ACT_OR`
- `ACT_ISASCII`
- `ACT_MACROCLASS`
- `ACT_END`

The serializer copies the validated raw type record rather than converting
operands to decoded values and back. This preserves the original opcode,
signed length byte, byte ordering, embedded zero bytes, zero-length values,
filename patterns, and action grouping. The MP3 sequence, for example, remains
the exact original bytes rather than being normalized into a different
representation.

No stored filename pattern is converted to a regular expression. Unsupported
actions are still rejected; preservation does not weaken parser validation.

## Hierarchy generation

The parser records transitions in source order. It maintains the parent for
the next record while accepting a downward transition or one or more upward
transitions. The decoded `parent_index` and `generation` fields are retained
for normal read-only behavior, while the original transition bytes are copied
unchanged for serialization.

This matters because an input can represent the same logical tree with
different valid transition placement. A canonical tree walk could reproduce
the tree but need not reproduce its exact byte stream. Raw transitions are
therefore part of the lossless guarantee.

## Hunk layout and two-pass sizing

`deficons_serialize_size` and `deficons_serialize` perform the same
validation and first-pass calculation. The payload size is the sum of the
preserved records and transitions, the final `TYPE_END` byte, and zero bytes
needed to align to a four-byte hunk boundary.

The supported layout is:

```text
preserved HUNK_HEADER fields
HUNK_DATA or HUNK_CODE
data longword count
raw type/action stream
TYPE_END
zero padding to a longword boundary
HUNK_END
```

The original resident-name and hunk prefix bytes are retained in the owned
source buffer. The two hunk-size longwords are rewritten from the newly
calculated aligned payload size. Padding and `HUNK_END` are emitted explicitly.
All writes are byte-wise big-endian; there are no unaligned multi-byte loads.

The current 128 KiB database, 512-type, 128-generation, and 255-byte name
limits remain enforced. Calculations check `size_t` overflow, hunk limits, and
record boundaries. `deficons_serialize` writes no bytes until its validation
and complete size calculation succeed. An undersized destination returns the
required size.

## Error handling

Parser and serializer errors are explicit and structured. Parser failures
identify an input offset where possible. Serializer errors distinguish invalid
arguments, an invalid parsed object, arithmetic overflow/limits, and an
undersized output buffer.

There are no silent defaults, partial success returns, FPU operations, dynamic
host-only dependencies, or production filesystem writes in the serializer.

## Byte-preservation guarantee

For a database parsed by `deficons_parse_database` and left unmodified, the
serializer guarantees:

- The same hunk prefix metadata.
- The same hunk type.
- The same ordered type-name bytes and action bytes.
- The same hierarchy controls.
- The same final terminator.
- Equivalent canonical zero padding.
- The same hunk trailer.

The archived sample's 2,752 generated bytes and SHA-256 match exactly, and the
generated output reparses to the same 124 names, parent indexes, generations,
and raw records.

This guarantee is intentionally limited to accepted, single-hunk databases.
It does not claim semantic compatibility with unsupported hunk types, unknown
action opcodes, multiple data hunks, relocations, future AmigaOS formats, or a
real Preferences editor round trip.

## Scalos reference and licensing

The pinned AROS contrib Scalos source at revision
`142b3ff4764d00ce57c4c9f97daf9d12560036cf` was consulted only as a technical
corroboration:

- `scalos/Plugins/Prefs/FileTypes/DefIcons.c`
- `scalos/include/DefIcons.h`

It corroborates the big-endian hunk header, action operand layouts, and the
`DOWN`/`UP` hierarchy model. This implementation is independently written
around the existing DefIconsCLI parser and preserves the observed AmigaOS
sample representation instead of copying Scalos's canonical traversal.
No substantial Scalos source is included.

Consulting source for protocol facts does not establish permission to copy its
implementation. Any future imported Scalos-derived code must be reviewed
against the applicable file and project license before inclusion.

## Tests

`tests/test_serializer.c` covers:

- The 2,752-byte archived database and its expected SHA-256.
- Exactly 124 types and successful reparsing of generated output.
- Byte comparison with the first differing offset/value on failure.
- Rebuilt names, parent relationships, and raw action sequences.
- A 255-byte type name.
- Multiple roots and sibling records.
- Multiple nested levels and a two-level ascent.
- Empty recognition lists.
- Nonzero offsets, filename patterns, binary zero bytes, negative signed
  lengths, OR alternatives, implicit AND, and no-operand actions.
- Four-byte hunk alignment and padding.
- Undersized output and malformed serializer state.

The existing parser suite continues to cover malformed headers, unknown
actions, truncation, hierarchy underflow, excessive name length and depth.
The serializer fixture also relies on those parser failures rather than
writing malformed output as if it were successful.

Run with:

```text
make test
make test-amiga-serializer
make
```

## Future editing boundary

Future work can distinguish untouched raw records from newly constructed or
modified records by extending `DeficonsRawRecord` into a tagged preserved/
constructed representation. Before allowing insertion, it must:

1. Validate the parent and desired source-order position.
2. Build a complete type name and action sequence.
3. Recalculate affected hierarchy transitions.
4. Rebuild the hunk length and padding.
5. Reparse and structurally validate the generated database.
6. Stage and back up output without writing ENV or ENVARC until explicitly
   authorized.
7. Provide a rollback path and real-Amiga compatibility evidence.

Insertion and leaf-only deletion are implemented through the production
`IMPORT JSON` and `DELETE` commands; arbitrary rule editing remains outside
the current command interface.

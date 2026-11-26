# DefIcons JSON import validation design

**Historical design context:** The JSON import commands, module link and
validation described here belong to the earlier JSON implementation.
Current production uses INI; see [project status](PROJECT_STATUS.md).

## Status and scope

The `DefIconsType` importer validates one portable type definition exported by
DefIconsCLI and reconstructs that type's binary record in memory. It is used
by the production 68000 `IMPORT JSON` command. Import remains offline:
the command merges into a separate explicitly named file and does not write
`ENV:` or `ENVARC:`, install preferences, activate recognition rules, or
provide ADDTYPE/DELTYPE/APPLY/SAVE behavior.

The portable module is `src/deficons_json_import.c`. It uses only C library
facilities, fixed integer arithmetic and bounded allocations. The
implementation follows the same VBCC 68000-compatible source policy as the
existing parser and JSON exporter and is linked into the production
Amiga executable.

## Architecture and ownership

`deficons_json_import_type` accepts a byte buffer and fills a
`DeficonsJsonImportType` only after the complete document has passed every
validation stage. The result contains:

- The validated type and optional parent names.
- The complete NUL-terminated name plus opcode/operand stream and final
  `ACT_END`.
- The record byte count.
- The action count.

The result owns its `record` allocation. Call
`deficons_json_import_free` exactly once when finished. Failed imports return a
cleared result. The caller retains ownership of the original JSON buffer.

Errors contain a status, the byte offset where failure was detected, and a
short schema field path. The path is diagnostic context rather than a promise
of exact source location for every semantic mismatch.

## JSON parser and compatibility policy

The parser is schema-specific and does not build an unrestricted JSON object
model. It nevertheless parses JSON property order independently and handles
JSON whitespace, strings, escapes, integers, `null`, objects and arrays. It
validates UTF-8, rejects malformed and surrogate escapes, and rejects strings
whose decoded code points cannot represent the byte-oriented DefIcons fields.

Version 1 accepts exactly these top-level fields:

- `schemaVersion`: integer `1`.
- `format`: `"DefIconsType"`.
- `type`: one object.

The type object accepts exactly `name`, `parent`, and `rules`. Names are
non-empty printable ASCII strings of at most 255 bytes; `parent` is either the
same kind of name or `null`. Duplicate properties and unsupported properties
are errors at every object level. Missing fields are never inferred.

Each rule has `opcode`, `action`, and `rawOperandsHex`, plus exactly the decoded
fields required by its opcode. Fractions, exponents, negative zero, leading
zeroes, negative unsigned values, out-of-range values and integer overflow are
rejected.

## Action validation

The supported stream is:

| Opcode | Action | Raw operand validation |
| --- | --- | --- |
| 0 | `END` | Empty |
| 1 | `MATCH` | Big-endian u16 offset, signed byte length, `abs(length)` bytes |
| 2 | `SEARCH` | Signed byte length, `abs(length)` bytes |
| 3 | `SEARCHSKIPSPACES` | Signed byte length, `abs(length)` bytes |
| 4 | `FILESIZE` | Four bytes preserved as an unsigned 32-bit value |
| 5 | `NAMEPATTERN` | Exact bytes followed by one NUL terminator |
| 6 | `PROTECTION` | Big-endian mask and value, four bytes each |
| 7 | `OR` | Empty |
| 8 | `ISASCII` | Empty |
| 20 | `MACROCLASS` | Empty |

`rawOperandsHex` is authoritative. The opcode, decoded offset, signed length,
comparison bytes, pattern, file-size value, and protection fields must describe
the same operand stream exactly. The signed length byte itself is retained,
including negative encodings. No filename-pattern translation or `FILESIZE`
comparison semantics are invented.

## Sequence validation

Rules retain array order and implicit AND. The stream must be non-empty and
contain exactly one final `END`. Leading `OR`, consecutive `OR`, `OR`
immediately before `END`, and any action after `END` are rejected. Other
combinations are preserved without semantic simplification, including
`ISASCII` followed by `MACROCLASS`, consecutive matching conditions, multiple
alternative groups, and explicit `END` alone.

The generated record is:

```text
type-name NUL
opcode operand...
...
ACT_END
```

Hierarchy transitions, hunk headers, payload termination, padding and hunk
trailers are deliberately absent; a future database merge layer owns those
concerns.

## Limits

The portable parser rejects:

- JSON input over 64 KiB.
- Reconstructed records over 16 KiB.
- More than 256 actions.
- More than 4,096 operand or pattern bytes per action.
- More than 255 bytes in a type or parent name.
- More than eight nested JSON containers.

All hexadecimal lengths, action-buffer growth, name/record additions and
integer conversions are range checked. Input buffers and allocation failures
do not produce partially accepted output.

## Host validator

Build and run:

```text
make test-json-import
build\deficons_validate_json.exe tests\fixtures\flac.json
build\deficons_validate_json.exe --show-hex tests\fixtures\flac.json
```

The validator is read-only. `--show-hex` only prints the reconstructed in-memory
record; it never creates a preferences database. Parse failures return nonzero
and write an `INVALID:` diagnostic with the field and byte offset; file access
failures are reported separately.

## FLAC reference

The checked fixture is 644 bytes with SHA-256:

```text
a5063a9683ee486a647b3e63cca84ef5d0900cd8527bc889a11dab6c40168a59
```

It imports as type `flac`, parent `sound`, with four actions and a 24-byte
record:

```text
666C61630001000004664C61430705233F2E666C61630000
```

Tests compare that exact sequence, not only decoded fields.

## Tests

The importer tests:

- Import all 124 types exported from the archived database and compare every
  reconstructed record with its original parser-owned record.
- Cover opcodes 0, 1, 2, 3, 4, 5, 6, 7, 8 and 20, including negative lengths,
  multiple alternatives, implicit AND, protection, file size, root types and
  `END`-only types.
- Verify property-order independence.
- Reject duplicate, unsupported and missing fields; malformed and trailing
  JSON; invalid UTF-8 and escapes; malformed integers and overflow; oversized
  input; invalid operand encoding and decoded-field mismatches; invalid rule
  ordering; and repeated invalid use.
- Exercise result destruction and invalid API arguments.

The temporary integration-test files are created under the operating system
temporary directory and removed after each test run. No preferences output is
generated.

## Production use

`DefIconsCLI IMPORT JSON FILE=<json> [DATABASE=<prefs>]
[REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>] OUTPUT=<new-prefs>` reads and
validates JSON before loading the destination
database. The JSON input buffer is released after record reconstruction.
`deficons_merge_insert_type` then validates the database, resolves the parent,
checks duplicate and ambiguous names, resolves and verifies the requested
child insertion boundary, serializes and reparses the result. The Amiga
adapter writes only to a private temporary file before renaming into an
absent requested output.

For REPLACE, `deficons_merge_replace_type` retains the existing type metadata
and parser-owned transition bytes. It removes the imported name prefix from
the validated record, prepends the stored name spelling, and substitutes only
that record at its original index. The resulting count, parents, generations,
ordering, transitions and unrelated records are verified after reparsing.
An absent JSON parent is accepted only for an existing root definition.

The strict importer limits remain unchanged: 64 KiB JSON, 16 KiB reconstructed
record, 256 actions, 4,096 operand bytes per action, and eight JSON nesting
levels. Peak production memory for the real 2,776-byte fixture is dominated by
these bounds and database representations, not by the JSON document model.

## Compatibility concerns and remaining limitations

Version 1 does not encode a database insertion position, icon association,
ancestor contents, hierarchy transitions or conflict policy. The importer
therefore validates an isolated type only. Production merge supplies the
separate destination validation and command-line positioning policy.
`FILESIZE` semantics
and the full DefIcons evaluator's Boolean semantics remain outside the claim
of this structural importer.

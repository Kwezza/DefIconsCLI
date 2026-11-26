# DefIcons JSON export design

**Historical design context:** The production-linked JSON exporter and
commands described here belong to the earlier JSON implementation. Current
production uses INI; see [project status](PROJECT_STATUS.md). Historical
JSON tests are not evidence of native INI validation.

## Status and scope

The JSON exporter is a production-linked, read-only representation of a
parsed DefIcons preferences database. The same portable module is used by the
AmigaShell `DefIconsCLI EXPORT JSON` command and the host utility. It never
modifies `ENV:`, `ENVARC:`, or the selected database.

The exporter uses the validated `DeficonsDatabase` owned representation. It
does not parse a second format, edit recognition rules, import JSON, write
preferences, or claim semantic compatibility with the official DefIcons
evaluator.

## Full-database schema

The top-level document has a stable `"schemaVersion": 1` and
`"format": "DefIcons"`. Its `database` object contains:

- `typeCount`: parsed type count.
- `hunkType`: `HUNK_DATA` or `HUNK_CODE`.
- `sourceSize`: complete source file size.
- `payloadOffset`: absolute source offset of the hunk payload.
- `payloadSize`: complete aligned hunk payload size, including the final type
  terminator and padding.

The `types` array preserves original depth-first database order. Each type has:

- `name`, preserving case and bytes.
- `parent`, the parent name, or `null` for a root.
- `parentIndex`, the zero-based source-order index, or `null`.
- `index`, the zero-based source-order index.
- `generation`, the parser's one-based depth.
- `hasChildren`.
- `binaryOffset`, the absolute file offset of the type-name byte.
- `recordSize`, the byte length from type name through `ACT_END`.
- `transitionSize`, the length of following hierarchy-control bytes.
- `rawRecordHex`, the complete record including its name and `ACT_END`.
- `hierarchyTransitionHex`, the exact `TYPE_DOWN_LEVEL`/`TYPE_UP_LEVEL` bytes.
- `rules`, including an explicit final `END` action.

All binary offsets in the JSON document are zero-based absolute file offsets.
Hexadecimal data is uppercase with no separators or `0x` prefix. Numeric fields
are JSON integers; 32-bit operand values are emitted as unsigned decimal
numbers. Their raw bytes remain available exactly in hexadecimal.

Names and pattern strings are ASCII-decoded JSON strings. Quotes and
backslashes are escaped. Control and non-ASCII operand bytes are emitted as
JSON `\u00XX` escapes; `rawOperandsHex` remains the lossless byte representation.
This does not turn arbitrary binary operands into C strings or UTF-8 data.

## Recognition actions

Each `rules` entry always has `opcode`, `action`, `binaryOffset`, and
`rawOperandsHex`. `rawOperandsHex` contains every byte after the opcode,
including a name-pattern NUL terminator where applicable.

| Opcode | Action | Decoded fields |
| --- | --- | --- |
| 0 | `END` | None |
| 1 | `MATCH` | `offset` as u16be, signed `length`, `bytesHex` |
| 2 | `SEARCH` | Signed `length`, `bytesHex` |
| 3 | `SEARCHSKIPSPACES` | Signed `length`, `bytesHex` |
| 4 | `FILESIZE` | Raw u32be as unsigned `value` |
| 5 | `NAMEPATTERN` | NUL-terminated `pattern` |
| 6 | `PROTECTION` | u32be `mask` and `value` |
| 7 | `OR` | None |
| 8 | `ISASCII` | None |
| 20 | `MACROCLASS` | None |

Signed lengths are retained exactly, while `abs(length)` bytes are exported in
hex. A negative sign's evaluator semantics are not added as inferred JSON
fields. The `FILESIZE` value is explicitly the raw unsigned 32-bit operand;
its AmigaOS comparison semantics remain unresolved.

Rules retain their exact action order. Adjacent actions are not reconstructed
into a Boolean expression, and explicit `OR` actions are never moved or
removed. The stream, raw record, and transition bytes are sufficient for exact
structural comparison; the JSON document is not currently an import format.

## Portable single-type schema

`deficons_json_export_type` reuses the validated database and the same action
writer, but emits a distinct schema:

```json
{
  "schemaVersion": 1,
  "format": "DefIconsType",
  "type": {
    "name": "mp3",
    "parent": "sound",
    "rules": [
      {
        "opcode": 5,
        "action": "NAMEPATTERN",
        "rawOperandsHex": "233F2E6D703300",
        "pattern": "#?.mp3"
      }
    ]
  }
}
```

The actual `rules` array always includes every original action in order and an
explicit final `END`. Each action retains `opcode`, `action`, and
`rawOperandsHex`; established decoded fields are identical to the full schema.
The parent is a required relationship represented by its exact name and
spelling, or `null` for a root.

The portable schema excludes source-specific `binaryOffset`, `index`,
`parentIndex`, `generation`, `hasChildren`, `recordSize`, `transitionSize`,
`rawRecordHex`, and `hierarchyTransitionHex` fields. It also excludes database
metadata, timestamps, paths, icon artwork, icon associations, and Default Tool
information. A selected macroclass exports only its own rules. Parents,
children, and ancestors are not automatically included. A future destination
must separately validate that the named parent exists.

`TYPE` lookup uses the existing ASCII case-insensitive comparator. Case-only
collisions are rejected as ambiguous. Lookup completes before the first stdout
write, so an unknown type produces a diagnostic and no JSON.

## Streaming and portability

`deficons_json_export` writes through a caller-supplied callback. It does not
allocate the JSON document or depend on a JSON library. Strings, numbers, raw
hex, actions, and records are emitted incrementally with fixed-size work
bounds. The reusable module uses portable C and no Amiga-specific or
Windows-specific API.

The Amiga command adapter writes small chunks directly with DOS `Write`,
retries positive partial writes, records DOS errors, and calls `Flush` after
the complete document. It does not allocate the JSON document. Integer
conversion and JSON escaping are implemented in the portable module without
locale- or floating-point-dependent formatting.

The parsed database is validated before the first output byte. Validation
checks framing, raw record continuity, names, operand boundaries, hierarchy
transitions, parent indexes, and final payload padding. Output callback
failures stop export immediately and return `DEFICONS_JSON_OUTPUT_ERROR`.

Property ordering, indentation, uppercase hex, escaping, and line endings are
fixed. Repeated exports of the same accepted database are byte-identical.

## AmigaShell command

```text
DefIconsCLI EXPORT JSON
DefIconsCLI EXPORT JSON >RAM:DefIcons.json
DefIconsCLI EXPORT JSON DATABASE=RAM:DefIconsSetting >RAM:DefIcons.json
DefIconsCLI EXPORT JSON TYPE=mp3 >RAM:mp3.json
DefIconsCLI EXPORT JSON TYPE=mp3 DATABASE=RAM:DefIconsSetting >RAM:mp3.json
```

Without `DATABASE`, the command tries `ENV:deficons.prefs`, then
`ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`. `DATABASE` is supported only for
`EXPORT JSON` and performs one explicit read-only lookup. The command emits no
banner, source message, icon data, or progress text on stdout. Diagnostics use
the AmigaDOS error stream. If a distinct diagnostic file is needed on
AmigaShell, use its `*>` redirection in addition to `>`.

Successful export returns 0, a valid empty database returns 5, and invalid
arguments, unknown/ambiguous types, and parse/read/output errors return 10.
Allocation failure returns 20.
The command does not provide JSON import, rule editing, a TEXT export, output
filename handling, or preference writing.

## Host utility

Build and run the Windows-host utility with:

```text
make build\deficons_export_json.exe
build\deficons_export_json.exe tests\DefIconsSetting test-output\deficons.json
build\deficons_export_json.exe tests\DefIconsSetting test-output\mp3.json TYPE=mp3
```

An existing output is refused unless `--overwrite` is supplied:

```text
build\deficons_export_json.exe INPUT OUTPUT --overwrite
build\deficons_export_json.exe INPUT OUTPUT TYPE=mp3 --overwrite
```

The utility refuses to target the input through the same path or a Windows
hard link. It validates the input with the existing parser before writing. On
parse or output failure it removes the failed output; diagnostics go to
standard error and the process returns nonzero. It does not emit progress text
to the JSON stream.

## Tests

Run:

```text
make test-json
make test
make test-amiga-json
make
```

The tests cover all 124 fixture types, canonical output, source order and
hierarchy, explicit `END`, absolute offsets, MP3, WAV, GIF, BRUSH,
AmigaGuide, protection, file size, ASCII, macroclass, and complex load-module
rules. Targeted tests additionally cover MP3, GIF, BRUSH, LOADMODULE, PREFS,
ASCII, POSTSCRIPT, KICKSTART, SOUND, a root with only the explicit `END`,
case-insensitive lookup, ambiguity, deterministic output, callback failures,
portable-field exclusion, and serializer-generated input equivalence.
Python's standard-library JSON parser verifies every generated document. The C
suite verifies output errors, invalid parsed state, and equality with a
serializer-generated database. CLI tests cover existing output, overwrite,
input aliasing, missing/truncated input, malformed input, invalid combinations,
unknown/ambiguous types, and invalid paths.

The archived fixture is 2,752 bytes with SHA-256
`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
The generated `test-output\deficons.json` is a deterministic export of that
fixture.

## Real-Amiga result

On 19 November 2026, the `-cpu=68000` production executable was tested at
`192.168.0.86` on AmigaOS 3.2 (Kickstart 47.111, Workbench 47.5), CPU 68030,
FPU 68882. The fixture and executable uploads were downloaded and hash-
verified. The explicit fixture export and a separate live
`ENV:deficons.prefs` export both returned 0.

The PC reference and Amiga controlled export were 107,733 bytes each with
SHA-256 `78090458fa1c866a94d0183e2938681cdbdd098cd061042c65e853ac73d7bb30`.
They were byte-for-byte identical, valid schema version 1 JSON, and contained
all 124 types in original order. The live export also happened to match. The
test retained the executable, fixture, controlled JSON, and live JSON under
`RAM:DefIconsJSONTest/` without changing installed preferences or assigns.

A later targeted-export run on the same hardware used
`RAM:DefIconsTargetExportTest/`. The rebuilt executable was 57,692 bytes with
SHA-256
`c69454532e4c59b6f43ca27ba9e8191d95b2926255cc3e88a12117a39226e355`.
PC and Amiga targeted documents were valid and byte-identical for:

| Type | Bytes | SHA-256 |
| --- | ---: | --- |
| MP3 | 632 | `b8cf9fdfa534981d73a4b6389b6115e94621913b658bb260e4505a62da18f570` |
| GIF | 697 | `0472b5879bd58a14e26724489e45544917c42f30d8d23ab829f9d49f38a143df` |
| LOADMODULE | 969 | `06d2ab3e9ad63f6f70005a68612fd08b3a0e532a9f7fde83c08532c68526b014` |
| PREFS | 1,333 | `05a40a1b3a2349408c1db7873313cd45da8f047ca099cdcd8653b9835de6ad0c` |

The same run confirmed byte-identical full output at the original 107,733-byte
hash, case-insensitive `TYPE=Mp3`, return code 10 with zero-byte stdout for
unknown/invalid commands, and a successful live `TYPE=mp3` export.

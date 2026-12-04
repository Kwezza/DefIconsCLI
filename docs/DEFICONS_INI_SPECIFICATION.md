# DefIcons INI exchange specification

Status: implemented format version 1, updated 3 December 2026.

DefIconsCLI INI is a line-oriented exchange format for one recognition
definition or one complete recognition database. It does not describe icon
files, Default Tools, application installation, or live DefIcons preferences.
Complete `Scope=Database` import is full replacement and requires explicit
`REPLACE` authorisation.

## Byte and line encoding

- Files are byte-oriented ASCII-compatible text. Imported output is emitted
  deterministically using LF line endings.
- LF and CRLF input are accepted. Bare CR is rejected.
- Blank lines and whole-line comments are accepted. A comment starts with `;`
  or `#` after optional spaces or tabs.
- Spaces and tabs around property names, `=`, numeric fields, and comma
  separators are ignored. Spaces inside an unquoted value are retained.
- Property, section, and opcode names are case-sensitive.
- Type and parent names are case-preserving and limited to nonempty printable
  bytes `0x20` through `0x7E`, with at most 255 bytes.
- A quoted text value supports `\\`, `\"`, and `\xHH`. The latter preserves
  one byte. Unknown escapes are rejected. Type and parent names must still
  satisfy the printable-name rule.
- Inline comments are not recognized. A semicolon in a value is data.
- The import file limit is 65,536 bytes, the line limit is 8,448 bytes, and a
  reconstructed recognition record is limited to 16,384 bytes.
- At most 256 actions, including `END`, are accepted. A variable operand is
  limited to 4,096 bytes.

## Portable single-definition document

This is the single-definition form accepted by `IMPORT INI`:

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=flac
Parent=sound

[Rules]
Rule1=MATCH,0,4,664C6143
Rule2=OR
Rule3=NAMEPATTERN,"#?.flac"
Rule4=END
```

Sections and properties must occur in this order:

1. `[DefIcons]`
   - `Version=1`
   - `Scope=Type`
2. `[Type]`
   - `Name=<type>`
   - `Parent=<type>`; an empty value denotes a root definition.
3. `[Rules]`
   - contiguous `Rule1`, `Rule2`, ... properties.

Every property is required exactly once. Unknown properties, repeated
properties, out-of-order sections, skipped rule numbers, and content after the
`END` action are rejected. Blank lines and comments do not affect ordering.
There must be one `END` action, and it must be the final recognition action.

Values containing leading or trailing spaces, quotes, backslashes, or
non-printable bytes should be quoted. The exporter leaves ordinary printable
names unquoted and quotes filename patterns so they remain unambiguous.

## Rules and operands

Each rule has exactly one decoded representation. Recognition bytes are not
duplicated as both decoded fields and a second raw-operand field.

| Opcode | INI action | Operand fields |
|---:|---|---|
| 0 | `END` | none |
| 1 | `MATCH` | unsigned 0..65535 offset, signed -128..127 length, `abs(length)` bytes as uppercase hex |
| 2 | `SEARCH` | signed -128..127 length, `abs(length)` bytes as uppercase hex |
| 3 | `SEARCHSKIPSPACES` | signed -128..127 length, `abs(length)` bytes as uppercase hex |
| 4 | `FILESIZE` | raw big-endian 32-bit operand represented as unsigned decimal 0..4294967295 |
| 5 | `NAMEPATTERN` | quoted byte string followed by one binary NUL when reconstructed |
| 6 | `PROTECTION` | unsigned 0..4294967295 mask and value |
| 7 | `OR` | none |
| 8 | `ISASCII` | none |
| 20 | `MACROCLASS` | none |

Hex input is case-insensitive, must contain an even number of digits, and must
contain exactly the number of bytes declared by `abs(length)`. `END`, `OR`,
`ISASCII`, and `MACROCLASS` reject operands. Decimal input is base 10, does
not accept signs for unsigned fields, and rejects negative zero, overflow,
fractions, and exponents.

The binary action stream is authoritative. Negative `MATCH`, `SEARCH`, and
`SEARCHSKIPSPACES` length bytes are preserved exactly; DefIconsCLI does not
silently reinterpret their sign. The repository's binary-format
investigation records confirmed operand layouts but leaves some evaluator
details provisional, including exact negative-length case behavior and
`FILESIZE` signed/comparison semantics.

`OR` cannot be first, consecutive, or immediately followed by `END`.
Otherwise the parser deliberately retains the existing validated production
action stream; it does not invent a new recognition evaluator.

## Complete action examples

```ini
Rule1=END
Rule2=MATCH,8,-4,25415044
Rule3=SEARCH,9,406461746162617365
Rule4=SEARCHSKIPSPACES,-9,406461746162617365
Rule5=FILESIZE,4294967272
Rule6=NAMEPATTERN,"#?.mp3"
Rule7=PROTECTION,64,64
Rule8=OR
Rule9=ISASCII
Rule10=MACROCLASS
```

This is a syntax catalogue, not a meaningful single recognition program:
`END` must be final in an actual definition, and `OR` placement remains
subject to the action-order validation above.

## Empty and root definitions

An empty recognition definition is represented by one `END` action:

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=project
Parent=

[Rules]
Rule1=END
```

An empty `Parent` is the only root notation. Literal text such as `null`,
`root`, or `-` is parsed as a parent name and must then resolve in the source
database.

## Full-database document

`DefIconsCLI EXPORT INI` emits:

```ini
[DefIcons]
Version=1
Scope=Database
TypeCount=124

[Type]
Index=1
Name=project
Parent=

[Rules]
Rule1=END

[Type]
Index=2
Name=sound
Parent=project

[Rules]
Rule1=MACROCLASS
Rule2=END
```

For `Scope=Database`, every `[Type]` has a required 1-based `Index`. Type
order, parent names, and action bytes follow the parsed database exactly.
Each `RuleN` sequence starts at 1. `TypeCount` is the number of definitions.
Indexes must be contiguous and start at 1. Names must be unique, every named
parent must precede its child, and the resulting hierarchy is validated as one
complete database. `IMPORT INI` accepts this form only with `REPLACE`;
positioning switches are invalid because the document supplies total ordering.

## Commands

```text
DefIconsCLI EXPORT INI
DefIconsCLI EXPORT INI TYPE=<name>
DefIconsCLI EXPORT INI DATABASE=<path>
DefIconsCLI EXPORT INI TYPE=<name> DATABASE=<path>

DefIconsCLI IMPORT INI FILE=<path> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> DATABASE=<source> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> FIRST OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> LAST OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> BEFORE=<type> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> AFTER=<type> OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> REPLACE OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<path> [REPLACE] [DRYRUN|APPLY|SAVE]
DefIconsCLI IMPORT INI FILE=<full-database.ini> REPLACE OUTPUT=<new-prefs-file>
DefIconsCLI IMPORT INI FILE=<full-database.ini> REPLACE SAVE
```

OUTPUT preserves create-only offline editing. OUTPUT, DRYRUN, APPLY and SAVE
are mutually exclusive; no destination mode defaults to DRYRUN. DATABASE is
accepted only with OUTPUT or DRYRUN, while direct modes use the installed
active database.

OUTPUT is create-only. Direct DRYRUN/APPLY/SAVE follow the existing installed
database transaction rules. Full-database replacement validates every record
before any destination is staged and never falls back to a merge merely because
the document is incomplete.

## Error handling and compatibility

The INI parser performs strict syntax, limit, operand, action-order, and
record reconstruction checks before any output file is created. The existing
merge path then validates the synthetic binary record with the production
parser and applies:

- parent and hierarchy resolution;
- case-insensitive ambiguity detection;
- replacement and positioning rules;
- output alias and protected-path checks;
- temporary output staging and readback verification;
- source-record preservation checks;
- the AmigaOS 3.2 editor compatibility guard for escaped rule length.

The INI format is versioned. An unsupported `Version` fails rather than being
silently interpreted.

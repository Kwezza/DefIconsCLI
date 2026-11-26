# AmigaOS 3.2 DefaultIcons editor crash investigation

**Historical investigation:** JSON examples and test outcomes describe the
builds and sessions investigated here. Current production uses INI; consult
[project status](PROJECT_STATUS.md) for the current guard and validation
boundaries.

## Scope and status

This was a host-side investigation of the eight historical fixtures in
`tests/fixtures/DefIconsVersions/`. No original fixture, production parser
policy, production JSON behavior, or Amiga executable was changed. No
preferences file was installed or activated and WinUAE was not launched.

The investigation reused the previously confirmed hunk and record boundaries
from `docs/DEFICONS_FORMAT_COMPATIBILITY.md`. Its new machine-readable output
is `docs/DEFICONS_OS32_EDITOR_RULE_INVENTORY.json`.

Terms used below:

- **Confirmed** means directly measured in fixture bytes or by a host test.
- **Hypothesis** means a possible explanation not established by this
  repository's evidence.
- **Not established** means the official AmigaOS 3.2 editor implementation was
  not available, so internal buffer behavior cannot be asserted.

The concise result is:

1. The OS4.1 `country` record is structurally ordinary but has an extreme
   escaped representation: 42 raw bytes expand to 132 display characters.
2. It exceeds the native OS3.2 fixture's maxima of 40 raw bytes and 40
   escaped characters.
3. Escaped-string expansion is credible but not proven as the crash cause.
4. No DefIconsCli memory corruption was found in the exercised parser,
   exporter, importer, merge, or serializer paths.
5. DefIconsCli preserves country-like binary data for read-only workflows, but
   database-writing paths now reject recognition operands requiring more than
   80 escaped display characters. Exactly 80 remains accepted. This is an
   editor-safety policy, not a format limit.

## Reproduction

The host-only rule analyzer and length-boundary tests are in
`tests/test_rule_lengths.c`. The exact historical binary and JSON round trips
were added to `tests/test_json_import.c`.

```text
make tests/test_rule_lengths.exe
tests\test_rule_lengths.exe
tests\test_rule_lengths.exe --inventory > docs\DEFICONS_OS32_EDITOR_RULE_INVENTORY.json
tests\test_json_import.exe tests\fixtures\flac.json tests\DefIconsSetting
```

The diagnostic preferences generator is:

```text
tests\test_rule_lengths.exe --generate-fixtures tests\generated\DefaultIconsCrashInvestigation
```

The generated files were separately validated with
`tests/test_format_compatibility.exe`. All twelve derivatives parse
successfully, contain 125 unique types, have a valid hierarchy, and serialize
back to the same bytes.

### Manual result added on 2026-11-20

The combined `EscapedLength-040-to-140.prefs` fixture was loaded in the
AmigaOS 3.2 preferences editor. Every operand is 40 raw bytes. Entries through
escaped length 110 worked, but selecting `escape120` crashed the editor
instantly.

This is direct evidence against a pure 40-byte raw operand limit. However, the
subsequent `EscapedLength-110-to-121.prefs` result showed that escaped length
120 alone is not sufficient: every one-character step through 121 worked in
that file.

The two `escape120` operands differ in byte composition:

| File | Raw | Escaped | NUL bytes | Quote bytes | Ordinary printable bytes | Result |
|---|---:|---:|---:|---:|---:|---|
| `EscapedLength-040-to-140.prefs` | 40 | 120 | 24 | 8 | 8 | immediate crash |
| `EscapedLength-110-to-121.prefs` | 40 | 120 | 21 | 17 | 2 | stable |

Both records have the same opcode, match offset, length, and type name. The
crashing operand starts with 24 NUL bytes; the stable operand starts with 21.
This shifts the leading explanation toward the number or arrangement of NUL
bytes, or an interaction between binary bytes and the editor's escape routine,
rather than a simple total escaped-string threshold.

`EscapedLength-110-to-121.prefs` tests each length from 110 through 121. It
keeps the same 40-byte operand length and 21-NUL prefix; successive records add
one quote so only one display character is added per step.

`EscapedLength120-NulMix.prefs` holds raw length and escaped length constant
at 40 and 120 while varying from 20 through 26 leading NUL bytes. Its quote
count is adjusted so every rule still displays as exactly 120 characters.

### NUL-mix manual result

In `EscapedLength120-NulMix.prefs`, `mixN23Q11` crashed. Its exact operand is:

```text
23 bytes of 00, then 11 bytes of 22 ("), then 6 bytes of 41 ("A")
```

Under the investigation's display convention it expands as:

```text
23 * \x00 + 11 * \" + 6 * A = 92 + 22 + 6 = 120 display characters
```

The preceding `mixN22Q14` record also displays as 120 characters, but begins
with only 22 NUL bytes:

```text
22 * \x00 + 14 * \" + 4 * A = 88 + 28 + 4 = 120
```

Therefore `q11` is not independently special. It identifies the first tested
record whose leading NUL run reaches 23 bytes and whose initial all-NUL escaped
prefix reaches 92 characters.

This needs one fresh-process confirmation because selecting earlier records
could leave corrupted state. Next controls are:

1. Select `mixN23Q11` immediately after opening a fresh editor.
2. Select `mixN22Q14` immediately in another fresh process.
3. Test 23 total NULs separated by printable bytes.
4. Test 22 leading NULs with the same remaining 18-byte suffix used by the
   failing record, allowing escaped total length to differ.

Those distinguish a 23-NUL/run boundary from accumulated selection damage.

The attached screenshot from the first selection shows:

- `mixN23Q11` selected;
- the icon preview present;
- the long escaped operand displayed in the matching rule gadget;
- the editor otherwise responsive.

In a subsequent run, the second selection succeeded but removed the preview
icon, and a third selection crashed. The next sequence should therefore record
preview lifetime separately from the final crash:

1. Fresh process, `mixN23Q11` once: record whether the preview exists.
2. Click the same entry repeatedly until the preview disappears or the editor
   crashes; record the exact click number.
3. Repeat with Advanced Settings closed.
4. Fresh process, alternate `mixN22Q14` and `mixN23Q11`.
5. Close and reopen Advanced Settings without changing the selected type.

This separates repeated-selection disposal from rule-gadget and icon-preview
ownership.

The decisive follow-up is that repeated clicks on `mixN23Q11` remain stable
while Advanced Settings is closed. Enabling Advanced Settings while that type
is selected, followed by clicking it again, reproduces the crash.

This localizes the direct trigger to Advanced Settings: creation or destruction
of the detailed match display and its associated string/gadget state. Ordinary
type selection and preview loading are not sufficient. The preview disappearing
may be a secondary symptom after Advanced Settings has corrupted state.

The installed MinGW GCC has no usable AddressSanitizer/UBSan runtime.
WSL was available, but its environment had no `cc`, `gcc`, or `clang`, so
sanitized linking could not be run. The strict `-Wall -Wextra -Werror
-pedantic` MinGW builds and focused tests passed. Passing these tests is not a
claim of comprehensive memory safety.

## Inventory method

For `ACT_MATCH`, raw operand length means the signed-length magnitude, not the
three-byte offset/length prefix. For `ACT_SEARCH` and
`ACT_SEARCHSKIPSPACES`, it means the magnitude after the one-byte signed length.
For a `NAMEPATTERN`, it excludes its terminating NUL. AROS/Scalos opcodes 10,
11, 12, and 14 are included using their structurally confirmed layouts from
the previous investigation.

Display escaping used an explicit analytical convention:

- printable ASCII other than `"` and `\`: one character;
- `"` and `\`: two characters;
- byte below `0x20`, or byte `0x7f` and above: four characters as `\xHH`;
- terminating NUL: one additional character when requested separately;
- surrounding quotation marks: two additional characters.

The normalized complete description strings used for display-length analysis
are:

```text
MATCH:               Contains "<escaped>" At Offset: <decimal-offset>
SEARCH:              Searches For "<escaped>"
SEARCHSKIPSPACES:    Searches For "<escaped>" (Skip Spaces)
NAMEPATTERN:         Name Matches "<escaped>"
extension opcodes:   <operation>: "<escaped>"
```

These are investigation labels, not claims about the exact labels or storage
strategy in the official editor.

## Exact OS4.1 `system` records

The payload starts at absolute file offset 32.

| Path | Type index | Record absolute / payload offset | Record size | Transition | Actions |
|---|---:|---:|---:|---|---|
| `project/system` | 2 | 79 / 47 | 9 | `01` | `MACROCLASS`, `END` |
| `project/system/catalog` | 3 | 89 / 57 | 24 | none | `MATCH`, `END` |
| `project/system/country` | 4 | 113 / 81 | 55 | none | `MATCH`, `END` |
| `project/system/class` | 5 | 168 / 136 | 17 | none | `NAMEPATTERN`, `END` |
| `project/system/crossdos` | 6 | 185 / 153 | 11 | none | `MACROCLASS`, `END` |

The system transition byte `01` descends into the system branch. The zero
transition size on the four following records means they are sibling records
under `system`; there is no unusual transition attached to `country`.

### `catalog`

Raw record:

```text
63 61 74 61 6C 6F 67 00 01 00 08 0B
43 54 4C 47 46 56 45 52 00 00 00 00
```

`MATCH` begins at absolute offset 97 and payload offset 65.

- match offset: 8;
- encoded length byte: `0B` = signed 11, unsigned 11;
- raw operand:
  `CTLGFVER\0\0\0`;
- embedded NULLs: 3;
- non-printable bytes: 3;
- printable ASCII bytes: 8;
- escaped bytes: 3;
- escaped display length: 20;
- escaped length plus terminating NUL: 21;
- escaped length including quotation marks: 22;
- normalized complete description length: 44.

This matches the screenshot transcription's apparent meaning.

### `country`

Raw record:

```text
63 6F 75 6E 74 72 79 00 01 00 08 2A
50 52 45 46 50 52 48 44 00 00 00 06 00 00 00 00 00 00
43 54 52 59 00 00 01 F8 00 00 00 00 00 00 00 00 00 00
00 00 00 00 00 00 00 00
```

`MATCH` begins at absolute offset 121 and payload offset 89.

- hierarchy: `project/system/country`;
- match offset: 8;
- encoded length byte: `2A` = signed 42, unsigned 42;
- operand:
  `50 52 45 46 50 52 48 44 00 00 00 06 00 00 00 00 00 00`
  `43 54 52 59 00 00 01 F8 00 00 00 00 00 00 00 00 00 00`
  `00 00 00 00 00 00 00 00`;
- decoded display:

```text
PREFPRHD\x00\x00\x00\x06\x00\x00\x00\x00\x00\x00CTRY\x00\x00\x01\xF8\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00
```

- embedded NULLs: 27;
- non-printable bytes: 30;
- printable ASCII bytes: 12;
- characters requiring escaping: 30;
- escaped display length: 132;
- escaped length plus terminating NUL: 133;
- escaped length including quotation marks: 134;
- normalized complete description length: 156.

There is no signed/unsigned disagreement: `0x2A` is 42 in both
interpretations. The operand exactly fits the declared magnitude. There is no
unknown opcode, truncated operand, embedded record boundary, unsupported
combination, or unusual transition in the record. The record is not marked as
a macroclass; its parent `system` is.

### `class` and `crossdos`

`class` contains a NUL-terminated `#?.class` name pattern:

```text
63 6C 61 73 73 00 05 23 3F 2E 63 6C 61 73 73 00 00
```

`crossdos` is macroclass-only:

```text
63 72 6F 73 73 64 6F 73 00 14 00
```

Neither has the binary expansion characteristic of `country`.

## Inventory across all fixtures

The counts below cover variable-data recognition operands as defined above.

| Fixture | Types | Variable operands | Maximum raw | Maximum escaped | Maximum description | Largest escaped rule |
|---|---:|---:|---:|---:|---:|---|
| AmigaOS 4.0 | 111 | 141 | 25 | 42 | 66 | `project/bitmapfont` MATCH |
| AmigaOS 4.1 | 383 | 225 | 68 | 132 | 156 | `project/system/country` MATCH |
| AROS | 171 | 266 | 40 | 42 | 66 | `project/tool/font` MATCH |
| DefIcons44 | 153 | 209 | 40 | 42 | 66 | `project/tool/font` MATCH |
| NewIcons V4 | 117 | 154 | 25 | 42 | 66 | `project/tool/font` MATCH |
| AmigaOS 3.2 | 124 | 195 | 40 | 40 | 64 | raw: `project/tool/library`; escaped tie: `project/tool/keymap` |
| AmigaOS 3.9 | 155 | 210 | 40 | 42 | 66 | `project/tool/font` MATCH |
| Scalos | 171 | 266 | 40 | 42 | 66 | `project/tool/font` MATCH |

Across signed `MATCH`, `SEARCH`, and `SEARCHSKIPSPACES` operands, 1,237 rules
were observed: 1,054 positive/zero and 183 negative. The smallest observed
encoded value was `-23` (`0xE9`); no historical rule exercised `-128`.
This is why `-128` was also covered by a generated test.

### Native OS3.2 maxima

The native fixture reaches 40 escaped characters in two different ways:

1. `project/tool/library` is a 40-byte, entirely printable
   `NAMEPATTERN`.
2. `project/tool/keymap` is only 10 raw bytes, all NUL, and expands to 40
   escaped characters.

This is useful evidence that the standard database already contains
NUL-heavy expansion and a 40-byte raw pattern, but it does not establish any
formal implementation limit.

`country` is only 2 raw bytes longer than the OS3.2 raw maximum, but its
escaped representation is 92 characters longer and its normalized complete
description is 92 characters longer than the relevant OS3.2 maximum.

### Threshold crossings

Counts use strict `>` comparisons. The complete per-rule values are in the
JSON inventory.

| Fixture | >16 raw / escaped | >32 raw / escaped | >64 raw / escaped | >80 raw / escaped | >128 raw / escaped | >256 raw / escaped |
|---|---:|---:|---:|---:|---:|---:|
| 4.0 | 8 / 13 | 0 / 2 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 4.1 | 9 / 17 | 3 / 4 | 1 / 2 | 0 / 1 | 0 / 1 | 0 / 0 |
| AROS | 12 / 20 | 1 / 3 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| DefIcons44 | 9 / 14 | 1 / 3 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| NewIcons V4 | 4 / 7 | 0 / 2 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| OS3.2 | 9 / 13 | 1 / 2 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| OS3.9 | 9 / 15 | 1 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| Scalos | 12 / 20 | 1 / 3 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |

Only `country` crosses 80 or 128 escaped characters. It crosses the normalized
description boundaries at 64, 80, and 128, but not 256. Its raw magnitude
crosses 32 but not 64.

The OS4.1 rules over 32 raw bytes are:

| Path | Raw | Escaped | Description | Character mix |
|---|---:|---:|---:|---|
| `project/system/country` | 42 | 132 | 156 | 27 NUL, 30 non-printable |
| `project/system/keymap` | 33 | 39 | 63 | 2 non-printable, no NUL |
| `project/ascii/www/svg` | 68 | 75 | 99 | one newline, otherwise printable |

`project/archive/emu/gba` is a shorter counterexample: 13 raw bytes expand to
34 because 7 bytes are non-printable and 2 are NUL.

## Escaped-string hypotheses

### Consistent with the measured data

A defect involving display allocation would be plausible if the official editor:

1. allocated from raw binary length but later emitted `\xHH`;
2. omitted the terminating NUL from allocation;
3. omitted quotation marks or description text;
4. used a fixed 32-, 64-, 80-, or 128-character destination for the
   combined description;
5. used `strlen()` on a binary operand, causing inconsistent copying or
   bookkeeping;
6. copied and then measured a truncated escaped result;
7. failed to account for escaped quotes or backslashes.

`country` is especially capable of exposing such errors because 30 of 42 bytes
require expansion and 27 are embedded NULs. A raw-length allocator would
reserve 42 bytes for 132 escaped characters before quotation marks, offset
text, or terminator.

The observation that closing Advanced Settings appeared to improve stability
is consistent with a defect in rule-list or description construction: the
advanced view is the place where the expanded text is most likely needed.

### Not established and contradictory evidence

- The official implementation is not present, so none of the allocation
  mechanisms above is confirmed.
- OS3.2 `keymap` already contains ten NUL bytes and expands from 10 to 40.
  Therefore embedded NUL alone is not enough to explain a crash.
- OS3.2 accepts a 40-byte printable pattern, and several historical databases
  contain 42-character escaped font descriptions. Escaped length above 40 is
  historical, although values above 42 are not proven in OS3.2.
- `svg` is longer than `country` in raw bytes (68 versus 42), but much shorter
  after escaping (75 versus 132). Testing both would distinguish raw-length
  from escape-expansion hypotheses.
- `class` and `crossdos` are adjacent and ordinary despite occupying the same
  system branch, reducing the likelihood that hierarchy position alone is the
  cause.
- `country` is only 2 raw bytes beyond the native OS3.2 maximum. A pure raw
  length limit exactly between 40 and 42 would be possible but unusually
  specific and is not supported by direct implementation evidence.
- `country` may expose corruption created earlier, and selecting it may merely
  make that corruption visible.

Overall, display-expansion corruption ranks as a useful leading hypothesis, not
a diagnosis.

## Alternative hypotheses

### Record or operand semantics

The structural interpretation is unambiguous under the confirmed core format:
the rule has opcode `MATCH`, offset 8, signed magnitude 42, and exactly 42
operand bytes. A correct length walk reaches `END` at the expected boundary.
There are no transition bytes on the record.

Malformed length handling is therefore not a strong explanation unless the
official editor interprets this opcode or signed length differently from the
historical structural representation. The data does not evidence such a
different interpretation.

### Rule-list gadget construction

The Advanced Settings observation supports investigating long display strings
and gadget creation. A fixed gadget label buffer, list-node allocation, or
font/text-size calculation could fail even if parsing the rule is correct.

### Disposal and previously selected state

A gadget disposed when changing selection could be freed using the wrong size
or accessed after disposal. A crash while selecting `country` does not prove the
allocating record was `country`; the previously selected `catalog` or another
rule could be involved. The observed progression should be reproduced with
fresh processes and controlled selection orders.

Manual testing of `mixN23Q11` provided stronger evidence for this class:
clicking it for the first time in a fresh process works. A second selection
also worked in a later run, but the preview icon then disappeared; a third
selection crashed. The screenshot taken after the initial selection shows both
the full icon preview and the long escaped rule, so the operand is not
immediately fatal when decoded, displayed, or used to locate the preview. At
least one successful re-creation cycle occurs before visible resource state is
lost. This makes repeated-selection gadget ownership, preview-object lifetime,
and disposal a higher-priority hypothesis than a simple display-length or
embedded-NUL limit.

### Icon inheritance

The corrected parent icon did not stop the crashes, making missing-icon lookup
an unlikely sole cause. It does not eliminate:

- a damaged icon owned by a different exact filetype;
- incorrect disposal or sharing of an inherited DiskObject;
- icon preview gadget state after changing selections.

The generated fixtures all use the existing `project` parent. For manual tests,
duplicate a known valid parent/default icon to each synthetic filetype name if
the editor still reports a missing preview. That isolates the rule from icon
inheritance without changing the rule bytes.

### Duplicate names and unrelated OS4.1 damage

The OS4.1 fixture contains duplicate historical names, but production parser
rejection occurs much later on the second `eps`. The official editor can load
the database, and the `country` record itself has no duplicate. Duplicate
lookup, selection, or icon resolution could still corrupt state elsewhere, so
the controlled single-insertion derivatives are important.

### Current ranking

1. **Advanced Settings rule-gadget disposal or re-creation state**: now the
   strongest fit;
   `mixN23Q11` can survive one or two selections, then loses its preview and
   crashes on another same-record selection. Repeated selection is stable with
   Advanced Settings closed, while enabling it and selecting again crashes.
2. **Escaped rule-description allocation or bookkeeping during re-selection**:
   remains strongly relevant because this is the content introduced by
   Advanced Settings, and the failing operand expands to 120 displayed
   characters.
3. **Earlier memory corruption made visible by selection**: plausible because
   `country` is an early OS4.1 record after the hierarchy is loaded.
4. **Icon preview ownership or inheritance**: weakened by the icon experiment,
   not eliminated.
5. **Malformed operand or transition**: contradicted by direct bytes and
   complete structural walks.
6. **Signed-length conversion**: contradicted by positive length `0x2A`.

## DefIconsCli source audit

### Parser

`src/deficons_parser.c`:

- The signed-length helper uses `abs`-equivalent magnitude without `strlen`.
- `ACT_MATCH`, `ACT_SEARCH`, and `ACT_SEARCHSKIPSPACES` verify remaining
  bytes before advancing.
- `-128` becomes magnitude 128, which is safe in `int`.
- The complete input is capped at 128 KiB; types, generations, and names
  are bounded.
- Type names are copied only after printable C-string validation and a
  255-byte maximum.
- Duplicate-name rejection is unchanged and remains the reason the real
  OS4.1 fixture cannot be exported through the production parser.

No parser overrun or binary truncation was found in these paths.

### JSON export

`src/deficons_json.c`:

- `output_json_string_bytes()` iterates an explicit size and never calls
  `strlen()` on binary match/search operands.
- Match/search operand bytes are emitted as `rawOperandsHex` and `bytesHex`.
- `NAMEPATTERN` is explicitly terminated and is escaped as JSON text after
  its length has been bounded by the structural walk.
- Quotes, backslashes, controls, and bytes at or above `0x7f` are escaped.
- Output is streamed through the writer callback. It does not allocate an
  escaped display buffer or concatenate a formatted rule description.
- `output_signed()` never receives a value outside `-128..127` for these
  operands.

The exporter therefore does not reproduce the suspected fixed-buffer failure
mode.

### JSON import

`src/deficons_json_import.c` and
`src/deficons_json_import.h`:

- Hex strings are decoded byte-wise after odd-length and range checks.
- Match/search length is limited to signed 8-bit `-128..127`.
- `rawOperandsHex`, signed `length`, decoded offset, and `bytesHex` must all
  agree.
- `bytesHex` and `rawOperandsHex` preserve embedded NUL and high bytes.
- Dynamic action storage is capped at 16 KiB with subtraction-safe checks.
- Input JSON is capped at 64 KiB; one operand is capped at 4,096 decoded
  bytes and action count at 256.

No binary byte was lost in the new exact `catalog`, exact `country`, `-128`
NULL-filled, `127` printable, or mixed quote/backslash/NUL/high-byte tests.
Oversized, odd-hex, invalid-hex, mismatch, truncated, and malformed cases were
already rejected by the existing integration test.

The importer does have intentional limits that are stricter than the binary
parser's 128 KiB database envelope. In particular, a structurally parsed
record larger than 16 KiB, or portable JSON larger than 64 KiB, cannot be
imported. No exercised historical fixture reaches these limits. This is an
explicit functional compatibility gap, not observed memory unsafety.

### Merge and serialization

`src/deficons_merge.c` validates an imported record by constructing a
standalone hunk and reparsing it. It then copies the record bytes into a new
candidate database, validates the destination, recomputes hierarchy
transitions, serializes, reparses, and verifies the inserted record.

`src/deficons_serializer.c` uses checked size additions, a 128 KiB output
ceiling, explicit output-capacity checks, and bounded `memcpy` calls over raw
record lengths. It does not use C-string functions for operands.

### Other string operations

The audit found `strlen`, `strcpy`, `strcat`, `sprintf`, and fixed buffers in
path/import/icon utility code. Those operations handle declared path or C-string
inputs and are not on the binary recognition-operand route. The rule route
uses raw pointers plus explicit lengths for binary operands. No rule-description
builder or escaped-rule fixed-size buffer exists in DefIconsCli.

## Host-side test results

Focused tests now cover:

- exact OS4.1 `catalog`;
- exact OS4.1 `country`;
- short printable operands;
- long printable operands;
- short and all-NULL operands;
- non-printable and high bytes;
- quote and backslash bytes;
- mixed printable, NUL, and non-printable bytes;
- signed `127`;
- signed `-128`;
- existing positive and negative historical signed lengths;
- malformed, truncated, oversized, and inconsistent JSON cases;
- parser-to-exporter-to-importer record equality;
- parser-to-serializer binary equality.

The exact `country` record remained 55 record bytes and reconstructed with all
42 operand bytes unchanged. The 128-byte all-NULL operand encoded as `0x80`
also survived parser/export/import/serializer round trips unchanged.

This establishes that DefIconsCli does not truncate binary operands at NUL or
lose bytes at the signed 8-bit boundaries exercised.

## Controlled OS3.2-derived preferences files

All generated files:

- use `tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs` as the byte source;
- insert one unique filetype as the first child of existing `project`;
- change no other record;
- have valid 125-type parser/serializer round trips;
- are separate from the original eight fixtures;
- are described in
  `tests/generated/DefaultIconsCrashInvestigation/manifest.json`.

| File | Raw | Escaped | Controlled purpose |
|---|---:|---:|---|
| `A-short-printable.prefs` | 1 | 1 | baseline short printable |
| `B-short-null-rich.prefs` | 4 | 13 | baseline embedded NUL |
| `C-long-printable.prefs` | 42 | 42 | 42-byte raw length, printable |
| `D-long-null-rich.prefs` | 42 | 132 | country-scale raw length and expansion |
| `E-exact-catalog.prefs` | 11 | 20 | exact OS4.1 catalog rule |
| `F-exact-country.prefs` | 42 | 132 | exact OS4.1 country rule |
| `G-country-length-printable.prefs` | 42 | 42 | raw-length control for country |
| `H-similar-escaped-country.prefs` | 33 | 132 | same escaped length with fewer raw bytes |
| `I-escaped-032.prefs` | 8 | 32 | 32-character boundary |
| `I-escaped-064.prefs` | 16 | 64 | 64-character boundary |
| `I-escaped-080.prefs` | 20 | 80 | 80-character boundary |
| `I-escaped-128.prefs` | 32 | 128 | 128-character boundary |

`D` is a country-shaped NUL-rich 42-byte control; `F` is the exact fixture
bytes. `C` and `G` intentionally duplicate the same controlled raw data at
present; keeping both names makes the intended experimental comparisons
explicit.

## Recommended manual AmigaOS 3.2 experiments

Do not perform these automatically. Test one file per fresh editor process and
repeat with Advanced Settings closed and open.

1. Run the unchanged OS3.2 base.
2. Run `A`, `B`, `I-032`, and `I-064` to establish controls.
3. Run `I-080` and `I-128` to look for escaped-length boundaries.
4. Run `H` at 132 escaped characters but only 33 raw bytes.
5. Run `F` with exact country bytes.
6. Run `C` and `G` at 42 raw printable bytes.
7. Run `E` with exact catalog bytes.
8. Run `D` to compare country-scale expansion without all exact `country`
   field values.
9. Select synthetic entries in forward and reverse order, then from a fresh
   process, to test disposal/previous-selection effects.
10. Repeat from a newly booted environment if a file follows another crash, so
    latent heap corruption does not contaminate the next observation.

For the fine boundary file, test `escape110` through `escape121` until the
first crash, then test that type directly in a fresh editor process. If 120 is
the first failure, also start separately at 119 and 120 to exclude an effect
from prior selections.

If an icon requester or corrupt preview appears, copy a known valid
`def_project.info` (or equivalent valid inherited icon) to the exact synthetic
`def_<type>.info` names and repeat. Do not use this as a substitute for
recording whether the rule still crashes.

Useful reproducibility evidence to record:

- exact file and synthetic type selected;
- Advanced Settings open or closed;
- selection sequence and previous type;
- whether first open alone, selection, or closure crashes;
- Guru number and task name;
- remaining editor process and new-process repeat;
- whether text truncates before failure;
- host MiniDump with the same variant.

## Implications and future safeguards

DefIconsCli can still parse and represent the exact `country` operand in
read-only workflows. Database-writing paths now perform a compatibility scan
over both the selected source database and imported record. They reject either
input if a variable recognition operand requires more than 80 escaped display
characters. The scan reports every violation without allocating an expanded
operand string.

Implemented safeguard:

1. Keep binary operand parsing length-based and retain raw hex in portable
   representations.
2. Accept 80 escaped characters and reject longer operands. The cutoff is a
   conservative twice-OS3.2 observed maximum and remains an
   editor-compatibility margin, not a raw-length or binary format limit.
3. Apply the same rule to source databases and imported records before output
   creation, with no override.
4. Keep read-only parsing/export unchanged so unusual historical rules remain
   inspectable and byte-preservable.
5. Report the type, opcode, byte offset, raw length, measured escaped length,
   and cutoff where available.
6. Keep the duplicate-name policy unchanged unless separately redesigned;
   it is unrelated to binary operand safety and required broader model work.

## Extended regression validation added on 2026-11-20

The host scanner now has an allocation-free callback form used to retain the
first report while continuing through every recognition record and clause.
The existing single-report APIs remain available to library callers.

Executed coverage includes:

- all violations in one imported record, with escaped lengths 81, 100, 132
  and 160;
- top-level, first-child, deep descendant, sibling and following-root
  ownership in a six-type hierarchy;
- independently valid 80-character operands separated by `OR`, confirming
  their combined length is not rejected;
- every byte value from `0x00` through `0xff`;
- exact 79, 80 and 81 boundaries, quotes, backslashes, embedded NUL and
  signed `-128`/`127`;
- all eight historical databases;
- a successful exact-80 merge followed by another valid merge;
- rejection of a subsequent 81-character import without changing the source;
- rejection of four incompatible imported clauses with every diagnostic
  present;
- preservation of existing destination bytes and absence of temporary output
  files after malformed JSON, unsupported opcode, duplicate name, unsafe
  source and unsafe imported-rule failures.

`make test` and the 68000 VBCC build passed without warnings. The resulting
executable was 92,176 bytes with SHA-256
`CDAB7283E8CB440B305500F0BBA3365ACEFE317F964110AA29F5EC75126A7EDE` (also
recorded in the regression report). Twenty host runs of
`tests\test_compatibility.exe` completed in
1,326.97 ms, or 66.35 ms per complete process run; this includes fixture
loading, parser setup and test output overhead rather than measuring only the
scanner.

Amigent resolved the requested `192.168.0.86` address, but the control daemon
refused the connection. No Amiga command-line execution, native-editor test,
or Amiga performance result is claimed from this session. Those observations
remain **BLOCKED** or **MANUAL REQUIRED** as applicable. See
`docs/DEFICONS_OS32_COMPATIBILITY_REGRESSION_TESTS.md`.

## Direct answers

1. **What is unusual about OS4.1 `country`?** It is a normal 42-byte
   positive-length binary `MATCH`, but 27 NULLs and 30 total non-printable
   bytes expand it to 132 display characters and 156 characters in the
   normalized description. It is the unique historical rule above 128 escaped
   characters.
2. **Does it exceed the largest native OS3.2 equivalent?** Yes. OS3.2 reaches
   40 raw bytes and 40 escaped characters; `country` reaches 42 and 132.
3. **Is expansion credible?** Yes, especially because Advanced Settings
   appears relevant and an allocation based on 42 raw bytes could understate
   the 132-character output. It is not confirmed.
4. **What alternatives remain?** Rule-list gadget allocation or disposal,
   previous-selection corruption, icon/object ownership, duplicate-name
   interactions elsewhere in OS4.1, and unrelated earlier heap damage remain
   possible.
5. **Which other filetypes might reproduce it?** The best OS4.1 candidate is
   `project/ascii/www/svg` (68 raw, 75 escaped, 99 description). Also inspect
   `project/system/keymap` (33/39/63) and `project/archive/emu/gba`
   (13/34, seven non-printable). For raw-length comparison, the OS3.2
   `project/tool/library` pattern reaches 40 printable bytes.
6. **Does DefIconsCli have similar vulnerabilities?** No similar escaped-text
   allocation was found. Exact country-like data remains lossless in read-only
   workflows. Write paths now reject source or imported rules longer than 80
   escaped characters. A parser/import JSON size-policy mismatch exists for much larger
   synthetic records, but it safely rejects them and is not a memory-corruption
   finding.
7. **Which controlled files should be tested next?** Start with `A`, `B`,
   `I-032`, `I-064`, `I-080`, `I-128`, then `H`, `F`, `C`/`G`, `E`, and `D`
   using fresh processes and both Advanced Settings states.

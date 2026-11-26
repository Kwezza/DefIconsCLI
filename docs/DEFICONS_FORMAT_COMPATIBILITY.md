# Historical DefIcons format compatibility investigation

**Historical context:** Fixture observations and test results are preserved,
but the source and build descriptions are a snapshot: the serializer and INI
exchange are now production-linked. See [project status](PROJECT_STATUS.md)
and current source for present architecture and support.

## Scope and conclusion

This investigation used only the eight fixtures in
`tests/fixtures/DefIconsVersions/` and the source currently in this repository.
No fixture was modified, no Amiga executable or production parser was changed,
and no compatibility conversion was attempted.

The short result is:

- All eight files are Amiga loadable-hunk databases with the same big-endian,
  single-hunk framing and the same packed DefIcons record family.
- The production parser completely accepts only the AmigaOS 3.2 fixture.
- The other seven files are rejected, but six are structurally complete after
  allowing repeated type names and contain no opcode unknown to the local
  format knowledge. AROS and Scalos are byte-identical and additionally use
  opcodes 10-14.
- The main current-parser defect exposed by this investigation is its global
  prohibition on duplicate type names. Repeated names are valid in the
  historical hierarchical streams, where equal names can identify nodes in
  different branches.
- Only AmigaOS 3.2 is safe to advertise as supported in version 1 under the
  parser's current ownership and lookup model.

**Confirmed** means directly observed in the fixture bytes or host-side parser
result. **Tolerant interpretation** means the read-only test walker used the
confirmed core operand boundaries and continued after the production parser's
first error. **Hypothesis** is reserved for semantic claims that the binary
alone cannot prove, notably exact evaluator behavior for signed lengths and
file-size comparisons.

## Reproduction

The host-only regression is implemented in
`tests/test_format_compatibility.c` and is part of `make test`:

```text
gcc -std=c99 -Wall -Wextra -Werror -pedantic -Isrc \
    -o tests/test_format_compatibility.exe \
    tests/test_format_compatibility.c \
    src/deficons_parser.c src/deficons_serializer.c

tests\test_format_compatibility.exe
```

The executable can also take explicit fixture paths to print a structural
walk, action inventory, parser result, nearby failure bytes, and round-trip
status. The normal no-argument mode asserts the eight historical outcomes and
runs generated corruption cases in memory.

The available MinGW GCC does not include AddressSanitizer or UBSan runtime
libraries (`-lasan` and `-lubsan` are unavailable), so sanitized linking could
not be run. The normal strict-warning host build and all corruption checks
passed.

## Existing parser architecture

### Loading

`src/main.c` reads up to `DEFICONS_MAX_DATABASE_SIZE + 1` bytes from, in order:

1. `ENV:deficons.prefs`
2. `ENVARC:deficons.prefs`
3. `SYS:Prefs/Env-Archive/deficons.prefs`

For a command-specific `DATABASE` path, it calls the same bounded file reader.
A size greater than 128 KiB is rejected before parsing.

Read-only production commands use either:

- `deficons_parse()`, returning a detached ordered `DeficonType` array; or
- `deficons_parse_database()`, retaining raw records for host editing/export
  workflows.

The parser does not evaluate whether an arbitrary input file matches a rule.
It validates the packed rule stream and produces names and hierarchy metadata.
The host JSON exporter decodes action operands for representation; the current
Amiga production recognition/dispatch code does not execute these rules.

### Structures

`src/deficons_types.h` stores each reconstructed type as:

- a fixed 255-byte-plus-terminator printable ASCII name;
- an integer parent index, or `-1` for a root;
- generation depth;
- whether the node has children.

`DeficonsDatabase` in `src/deficons_parser.h` additionally owns:

- the complete validated source bytes;
- one `DeficonsRawRecord` per type;
- payload offset and size;
- hunk size-field offsets;
- hunk kind;
- a validation cookie.

A raw record retains the name, encoded actions, `ACT_END`, and following
hierarchy transition bytes. This is sufficient for lossless byte copying but
does not by itself prove evaluator semantics for an unfamiliar rule.

### Serialization

`src/deficons_serializer.c` is a host-side, bounded raw-record copier. It is not
linked into the normal Amiga `AMIGA_OBJECTS` target and does not write `ENV:` or
`ENVARC:`. It:

- validates the parsed database and raw-record sequence;
- copies the original hunk prefix;
- copies every preserved record and hierarchy transition;
- writes the final type terminator, zero padding, updated hunk lengths, and
  `HUNK_END`;
- reparses as ordinary parser input in the host tests.

For the accepted OS 3.2 fixture it reproduced all 2,752 bytes exactly.
Serialization was deliberately not used as evidence for rejected fixtures.

### Provenance

`docs/PROJECT_STATUS.md` says this parser was adapted from the hierarchy and
action layout in iTidy2's `src/deficons/deficons_parser.c`, without its
allocator, logging, or GUI globals. `docs/DEFICONS_SERIALIZER_DESIGN.md` and
`docs/DEFICONS_BINARY_FORMAT_INVESTIGATION.md` separately record that a pinned
AROS/Scalos source tree was consulted to corroborate hunk framing and action
layouts. They explicitly state that no substantial Scalos implementation was
copied.

The current C source contains no AROS attribution or copied block that would
independently establish direct source-code lineage. The defensible conclusion
from this repository is therefore that AROS/Scalos were used as format
corroboration, while the implemented parser is independently structured around
the observed OS 3.2/iTidy2-compatible representation.

## Parser assumptions and validation

### Container

The parser accepts only a single Amiga loadable hunk:

```text
000003F3                 HUNK_HEADER, big-endian
optional resident names
00000000                 resident-name terminator
00000001                 exactly one hunk
00000000                 first hunk number
00000000                 last hunk number
N                        padded payload size in longwords
000003EA or 000003E9      HUNK_DATA or HUNK_CODE
N                        repeated payload size
payload
000003F2                 HUNK_END
```

All 32-bit fields are most-significant-byte first. The parser requires the
file to end immediately after that `HUNK_END`. Resident names are length-
checked but not retained as metadata separately from the raw hunk prefix.

The files are not IFF `FORM` files. `FORM` occurs inside recognition records
as a target-file signature; it is not the preferences container signature.
There are no IFF chunk boundaries to interpret at the outer level.

### Payload and hierarchy

A payload is a depth-first ordered stream:

```text
NUL-terminated printable name
zero or more encoded actions
00                               ACT_END
01 / 02 hierarchy controls       optional, zero or more
next record, or 00 TYPE_END
zero padding
```

`01` descends for the next record; `02` ascends one stored generation. The
final `00` after the last complete record ends the database. Names and action
strings have no general alignment.

Additional enforced limits are:

- 128 KiB total database;
- 512 types;
- 128 generations;
- 255 bytes for a name, excluding its terminator;
- printable ASCII bytes `0x20..0x7e` in names;
- exactly unique type names across the complete database;
- only zero padding after the payload terminator.

The global uniqueness rule is an internal `DeficonType`/lookup policy. It is
not a requirement of the seven historical streams that were rejected for that
reason.

### Action operand boundaries

The current parser validates lengths and skips these opcodes:

| Opcode | Local name | Operand bytes after opcode | Presence in all core fixtures |
| ---: | --- | --- | --- |
| 0 | `ACT_END` | none | yes |
| 1 | `ACT_MATCH` | 16-bit BE offset, signed byte length, `abs(length)` bytes | yes |
| 2 | `ACT_SEARCH` | signed byte length, `abs(length)` bytes | yes |
| 3 | `ACT_SEARCHSKIPSPACES` | signed byte length, `abs(length)` bytes | yes |
| 4 | `ACT_FILESIZE` | four raw bytes | yes |
| 5 | `ACT_NAMEPATTERN` | NUL-terminated AmigaDOS pattern | yes |
| 6 | `ACT_PROTECTION` | 32-bit BE mask and value | yes |
| 7 | `ACT_OR` | none | yes |
| 8 | `ACT_ISASCII` | none | yes |
| 20 | `ACT_MACROCLASS` | none | yes |

The operand boundaries are confirmed by all continued structural walks. Exact
case sensitivity follows from the signed length representation in prior local
investigation, but it is not independently executed by this parser.
`ACT_FILESIZE` remains intentionally raw: its four bytes are bounded and
preserved, but the exact signed/unsigned comparison semantics are not proven by
the files. This is a reason not to infer a recognition engine from parser
acceptance.

AROS and Scalos contain five additional opcode layouts:

| Opcode | Observed structure | Confirmed bytes/examples |
| ---: | --- | --- |
| 10 | NUL-terminated pattern/string | `10 "CD#?" 00`, `10 "RAM" 00`, `10 "#?smbfs" 00` |
| 11 | NUL-terminated pattern/string | `11 "#?usb#?" 00` |
| 12 | NUL-terminated path/device pattern | `12 ":VIDEO_TS/#?.VOB" 00` in the surrounding record |
| 13 | four raw bytes | `13 00 00 03 E8` |
| 14 | signed/absolute length byte plus bytes | `14 04 "LNX\0"` |

The structural layouts are confirmed. Local historical source names these as
DOS-device, device-name, contents, minimum-size and DOS-type operations, but the
production parser and evaluator do not implement their semantics.

## Fixture inventory

| Fixture | Size | SHA-256 | Initial 32 bytes |
| --- | ---: | --- | --- |
| AmigaOS 4.0 | 2,256 | `52D324410B59F800A5D51DF385434D69D41BB4F2F1DACED66922A4051C0432B8` | `000003F3 00000000 00000001 00000000 00000000 0000022B 000003EA 0000022B` |
| AmigaOS 4.1 | 4,932 | `226777B68703FF259492DB03C067F5086D0A181B36BDA9DC9DE3CB5A0D3991EC` | `000003F3 00000000 00000001 00000000 00000000 000004C8 000003EA 000004C8` |
| AROS | 3,944 | `39D9DE9D794C520E9BA687F99D2687A67FE38CC843E4602837D300DEBAD0A850` | `000003F3 00000000 00000001 00000000 00000000 000003D1 000003EA 000003D1` |
| DefIcons44 | 3,132 | `B63715C265037CCBCA7448CE9A41435366C9C17204D849F0F6C03DF72B405353` | `000003F3 00000000 00000001 00000000 00000000 00000306 000003EA 00000306` |
| NewIcons V4 | 2,264 | `FCF8636B4030DAD081B50AAAB6CEE5FEC5EB5718D5DB3B8DFFDB0003C6850D1F` | `000003F3 00000000 00000001 00000000 00000000 0000022D 000003EA 0000022D` |
| AmigaOS 3.2 | 2,752 | `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569` | `000003F3 00000000 00000001 00000000 00000000 000002A7 000003EA 000002A7` |
| AmigaOS 3.9 | 3,164 | `492A204E2D04233EB50A282D82E32CA448E7F9B4C21D4FE8C396E0454394504D` | `000003F3 00000000 00000001 00000000 00000000 0000030E 000003EA 0000030E` |
| Scalos | 3,944 | `39D9DE9D794C520E9BA687F99D2687A67FE38CC843E4602837D300DEBAD0A850` | `000003F3 00000000 00000001 00000000 00000000 000003D1 000003EA 000003D1` |

Every file ends with `000003F2` (`HUNK_END`). No explicit DefIcons format
version field was found. The differing longword at offset `0x14` is the hunk
payload length, not a version. Version/order labels therefore come from the
fixture paths, not from an on-disk version signature.

## Per-fixture binary findings

### AmigaOS 4.0

**Confirmed:** 2,256 bytes, one `HUNK_DATA` payload of 2,220 bytes, and 111
complete hierarchical types. The tolerant opcode inventory is `0:111`, `1:77`,
`2:24`, `3:1`, `4:1`, `5:39`, `6:1`, `7:28`, `8:1`, `20:15`. It consumes all
payload bytes and finds no unsupported core opcode. Recognizable records include
`project`, `script`, `empty`, `ascii`, `filearchive`, `email`, `html`, and IFF
signature rules.

**Production result:** rejected at absolute offset 725 with `MALFORMED` because
the `iff` name already exists earlier in the tree. A separate-tolerant walk
continues to the end and finds seven repeated names, including `video`,
`filearchive`, `music`, `sound`, and `riff`.

### AmigaOS 4.1

**Confirmed:** 4,932 bytes, 383 complete types, maximum generation 5, and full
payload consumption. The opcode inventory is `0:383`, `1:115`, `2:31`, `3:1`,
`4:2`, `5:78`, `6:1`, `7:55`, `8:2`, `20:246`. The larger count and numerous
`MACROCLASS` records distinguish its contents from the smaller databases, not
its container. Strings include `tool`, `system`, `catalog`, `country`, `class`,
`docky`, `filesystem`, `monitor`, and device patterns.

**Production result:** rejected at absolute offset 2,723 on the second `eps`
name. There are four repeated names total; no unsupported opcode occurs.

### AROS

**Confirmed:** 3,944 bytes, 171 complete types, maximum generation 5, and full
payload consumption. Core opcodes match the historical OS family, with the
additional inventory `10:3`, `11:1`, `12:1`, `13:1`, `14:1`. The file contains
Scalos-specific text such as `ScaFileType`, `Scalos filetype description`, and
`ScalosPrefs`, plus DOS/device rules near the end.

**Production result:** rejected much earlier, at absolute offset 1,375, on a
second `iff` name. Even after allowing repeated names, the current parser would
reject opcode 10 at payload offset 3,788 and later opcodes 11-14. Thirteen
repeated names were observed.

### DefIcons44

**Confirmed:** 3,132 bytes, 153 complete types, maximum generation 6, and full
payload consumption. The opcode inventory is `0:153`, `1:132`, `2:32`, `3:1`,
`4:3`, `5:44`, `6:2`, `7:41`, `8:1`, `20:21`. This is close in structure and
content to the OS 3.9 fixture, with classic `ascii`, `html`, `postscript`,
`mountlist`, `filearchive`, `java`, and `basic` records.

**Production result:** rejected at absolute offset 1,175 on a second `iff`.
Thirty duplicate names were found by the tolerant walk; no unknown opcode was
found.

### NewIcons V4

**Confirmed:** 2,264 bytes, 117 complete types, maximum generation 6, and full
payload consumption. The opcode inventory is `0:117`, `1:93`, `2:31`, `3:2`,
`4:3`, `5:28`, `6:2`, `7:22`, `8:1`, `20:19`. Strings include `ascii`, `html`,
`amigaguide`, `news`, `email`, `postscript`, `mountlist`, and source file
patterns.

**Production result:** rejected at absolute offset 929 on a second `iff`.
Twenty-five repeated names exist; no opcode is outside the core set.

### AmigaOS 3.2

**Confirmed:** 2,752 bytes, 124 types, maximum generation 4, no duplicate exact
names, and complete payload consumption. The opcode inventory is `0:124`,
`1:116`, `2:30`, `3:1`, `4:1`, `5:48`, `6:2`, `7:44`, `8:3`, `20:11`.
Representative records include `project`, `sound`, `picture`, `diskarchive`,
`document`, and `prefs`.

**Production result:** complete success. The reconstructed hierarchy begins
with `project`, whose first child is `sound`; its 124 names and parent indexes
reconstruct from the source stream. Serializing the parsed database produced
2,752 byte-identical bytes and reparsing produced the same structures.

### AmigaOS 3.9

**Confirmed:** 3,164 bytes, 155 complete types, maximum generation 6, and full
payload consumption. The opcode inventory is `0:155`, `1:133`, `2:32`, `3:1`,
`4:3`, `5:44`, `6:2`, `7:41`, `8:1`, `20:22`. Its classic type/rule vocabulary
closely resembles DefIcons44; the one-count differences in opcodes 5 and 20
show that it is not byte-identical.

**Production result:** rejected at absolute offset 1,201 on a second `iff`.
Thirty-one repeated names exist; no unsupported core opcode was found.

### Scalos

**Confirmed:** the file is byte-for-byte identical to the AROS fixture: same
3,944-byte size, SHA-256, hunk fields, names, hierarchy, opcode sequence, and
additional opcodes 10-14.

**Production result:** identical to AROS: rejected at offset 1,375 for repeated
`iff`; later opcodes 10-14 are unsupported. It is one format instance under two
fixture labels, not two compatible-format variants.

## Evidence of common ancestry

The binary evidence strongly supports a shared DefIcons format family without
proving shared source code:

1. Every file has the same eight-longword hunk prefix shape and a single data
   hunk. There is no outer IFF container.
2. Every file ends the single hunk with `HUNK_END`, with zero padding to a
   longword boundary.
3. Every complete type stream uses the same printable C-string name, action-end,
   `01` descend and `02` ascend controls.
4. All fixtures encode the core recognition opcodes with the same operand
   boundaries.
5. The exact 4.0, AROS, OS 3.2, OS 3.9, Scalos and 4.1 MP3 record bytes were
   found where present:

   ```text
   6D 70 33 00 05 23 3F 2E 6D 70 33 00 07 01 00 00 02 FF FB 00
   ```

   DefIcons44 and NewIcons V4 either use a different surrounding MP3 rule or
   omit the identical complete sequence; that is content variation, not a
   different container.
6. The exact `FILM` IFF-action record appears in 4.0, AROS, OS 3.9 and Scalos.
7. DefIcons44, OS 3.9 and AROS/Scalos contain closely related ordered record
   vocabularies and duplicate-name patterns.
8. AROS and Scalos are exactly identical, including the device extension tail.

These observations rule out a separate parser being required for the six
classic core-only fixtures. They do not make the production parser compatible:
its duplicate-name policy is incompatible with their hierarchies. AROS/Scalos
would additionally require deliberate support and semantics for opcodes 10-14.

## Recognition compatibility

### Confirmed structural compatibility

Filename patterns, fixed-offset binary matches, searches, filesize operands,
protection operands, logical separators, ASCII checks, and macroclass actions
all use the same byte-level representation in the seven core-compatible
fixtures. Hierarchical ordering and repeated names also follow the same
`DOWN`/`UP` model.

The files contain both implicit conjunction (adjacent actions) and explicit
`ACT_OR` separators. Rules preserve sequence order. No fixture contains evidence
for changing the production parser's current action lengths.

### Semantic limits

The binary files can confirm that an opcode and operand exist; they do not
execute the recognition engine. Remaining semantic uncertainties include:

- signed interpretation of `ACT_FILESIZE` values;
- detailed whitespace behavior of `ACT_SEARCHSKIPSPACES`;
- negative-length case behavior in every historical evaluator;
- user-visible labels and behavior for device/DOS-type extensions;
- whether equal node names are intentionally addressable by path rather than
  globally;
- rule precedence among equal-name sibling/branch nodes.

Therefore, “fully parsed structurally” is not the same as “all historical
recognition behavior has been demonstrated.”

## Host-side parser tests and safety

For every fixture the host suite asserts the observed parser status and exact
first error offset. For OS 3.2 it also asserts 124 records, key names and parent
relations, successful serialization, and byte-for-byte identity.

Generated in-memory variants of the OS 3.2 fixture cover:

- empty input;
- truncated HUNK header;
- truncated HUNK trailer;
- oversized/invalid hunk length;
- unknown action opcode;
- malformed/control bytes in a type name;
- hierarchy ascent underflow;
- unexpected trailing file data.

All cases returned a structured failure and no database. No fixture or generated
case crashed or emitted partial parsed data.

The parser checks subtraction bounds before reads, rejects action operand
truncation before advancing, caps all allocations through database/type/name
limits, and validates parent indexes before use. The investigation did not
expose a buffer overrun or integer-overflow crash in the exercised paths.

### Native AmigaOS 3.1 distinction

Host safety does not establish native compatibility on the 24 November 2026
floppy-boot guest. The 68000 production executable read and exported the valid
OS 3.2-format fixture correctly on AmigaOS 3.1, but an empty fixture caused a
guest reset before a diagnostic could return, and a valid offline JSON import
caused a Software Failure with illegal-instruction guru `8000 0004`, task
`002E52B8`. Repeating that valid import from a script with `Stack 32768`
did not prevent the guest failure.

This is not evidence that the parser's bounded host fixtures are incorrect,
nor is it enough to localize a native opcode or source statement. It does
mean the format's successful read-only native path cannot be generalized to
all parser failure paths or to IMPORT/serialization on OS 3.1. Those commands
remain blocked pending fault-address or instrumented-build evidence; the
documented version-1 OS 3.2 profile remains the only supported native target.

Two policy/diagnostic issues were found:

1. A repeated historical type name is classified as `MALFORMED` even though the
   remainder of the stream is structurally complete. That misstates a valid
   format feature as corrupt data and prevents all but the unique-name fixture
   from loading.
2. A valid AROS/Scalos core reaches `MALFORMED` on duplicate names before the
   parser reaches its first unsupported opcode. A future detector must scan or
   classify both issues rather than imply duplicate-name rejection is the only
   incompatibility.

No production behavior was weakened to make a fixture pass.

## Compatibility matrix

| Source | Identified format | Loads successfully | Fully parsed by current parser | Unknown rules | Round-trip status | Compatibility |
| --- | --- | --- | --- | --- | --- | --- |
| OS 3.2 | single HUNK data/packed DefIcons | yes | yes: 124 records and all payload bytes | none in core | byte-identical | **Fully compatible** for current read-only structure and raw serialization; evaluator semantics still not exercised by CLI |
| OS 3.9 | same core HUNK/record family | no | no; tolerant walk: 155 records, complete hierarchy | none | skipped after rejection | **Recognisable but unsupported** because repeated names violate current ownership/lookup policy |
| OS 4.0 | same core HUNK/record family | no | no; tolerant walk: 111 records, complete hierarchy | none | skipped | **Recognisable but unsupported** because of repeated names |
| OS 4.1 | same core HUNK/record family | no | no; tolerant walk: 383 records, complete hierarchy | none | skipped | **Recognisable but unsupported** because of repeated names |
| AROS | same core plus device extensions | no | no; tolerant walk: 171 records, complete hierarchy | 10-14 unsupported by production | skipped | **Compatible with extensions**, but currently unsupported |
| DefIcons44 | same core HUNK/record family | no | no; tolerant walk: 153 records, complete hierarchy | none | skipped | **Recognisable but unsupported** because of repeated names |
| NewIcons V4 | same core HUNK/record family | no | no; tolerant walk: 117 records, complete hierarchy | none | skipped | **Recognisable but unsupported** because of repeated names |
| Scalos | byte-identical to AROS | no | no; tolerant walk: 171 records, complete hierarchy | 10-14 unsupported by production | skipped | **Compatible with extensions**, but currently unsupported |

None of the eight is classified **Different format** or **Invalid**. These are
structural conclusions from continued walking; the current parser nonetheless
rejects seven of them.

## Recommendations for version 1

### Accepted set

Version 1 should accept only the exact currently understood profile:

- the single-hunk framing described above;
- no unsupported framing or additional hunks;
- globally unique names as required by the current `DeficonType` and command
  lookup model;
- only opcodes 0-8 and 20;
- a valid complete hierarchy;
- full payload and file consumption;
- values within the existing parser limits.

That policy supports the OS 3.2 fixture. OS-specific detection is not required
and is not possible from a file version field: the other files have the same
signature and no explicit version. A future OS 3.2-like file from another
implementation could be accepted if it satisfies the complete profile and all
rules are understood.

Do not accept OS 3.9, OS 4.0, OS 4.1, DefIcons44, or NewIcons V4 merely because
the HUNK prefix and core opcodes match. Their repeated names are incompatible
with global-name resolution and mutation behavior in the current implementation.
Do not accept AROS/Scalos until opcodes 10-14 and repeated-name semantics are
implemented and tested through the intended consumer, not merely decoded and
preserved.

### Detection policy

Format detection should be a combined decision, in this order:

1. fail non-HUNK signatures as `UNKNOWN_FORMAT`;
2. validate HUNK count, hunk kind, longword sizes, trailer, and exact file end;
3. classify truncation/size mismatch as `CORRUPT`;
4. validate every type-name/action boundary and hierarchy transition;
5. classify a valid core stream with an unsupported opcode as `UNSUPPORTED` or
   `PARTIALLY_UNDERSTOOD_EXTENSION`;
6. classify repeated names as `UNSUPPORTED_IDENTITY_MODEL` rather than corrupt
   data unless the target implementation explicitly adds scoped node identity;
7. require all bytes to be consumed before reporting success.

Suggested externally visible classifications are:

- `unknown format`: no recognised container signature;
- `unsupported format`: recognisable signature with additional hunk/opcode or
  identity requirements not implemented;
- `corrupt`: truncation, malformed length, invalid name, impossible hierarchy,
  or unexpected trailing bytes;
- `limit exceeded`: explicit type/name/database policy limit;
- `partially understood`: diagnostic-only classification for a known core that
  also contains extension opcodes;
- `success`: only after full structural validation and a supported profile.

### Future compatibility work

The smallest evidence-based next step is to design scoped filetype identity
before changing the duplicate-name rejection. The implementation must decide
whether commands address nodes by name, by hierarchy path, by stable source
index, or by explicit disambiguation. Resolver, JSON import/export, merge, and
serialization tests all depend on that choice.

After scoped identity is safe, add a read-only profile for core repeated-name
fixtures and verify independently selected rule/name/hierarchy expectations.
AROS/Scalos device opcodes should be a separate feature with evaluator tests;
preserving their unknown raw bytes is not equivalent to understanding them.

## Final answers

1. **Files loaded:** only AmigaOS 3.2.
2. **Completely understood:** only OS 3.2 under the current production parser
   and serializer contract. The other six core-only fixtures were fully
   structurally walked, but not represented safely by the current global-name
   model. AROS/Scalos add unimplemented opcodes.
3. **Demonstrably shared structures:** all eight share the same hunk container,
   packed record format, hierarchy controls, and core action encodings. AROS and
   Scalos are byte-identical. DefIcons44, OS 3.9, and the OS 4-era family show
   strong content overlap in addition to the shared framing.
4. **Rejected reasons:** OS 3.9, OS 4.0, OS 4.1, DefIcons44 and NewIcons V4 are
   rejected for duplicate exact names. AROS and Scalos are rejected for the
   same reason and would also be rejected for opcodes 10-14.
5. **Defects/unsafe behavior:** no memory-safety failure was observed in the
   host fixtures or generated corruption cases. The concrete defect is the
   overly global duplicate-name policy and its `MALFORMED` diagnostic. The
   parser validates rule lengths but does not implement a historical file
   recognition engine.
6. **Version 1 safety:** the OS 3.2-only profile appears safe for bounded
   read-only parsing and exact raw round-tripping, subject to its explicit
   limits and the unresolved semantic distinction noted for evaluator behavior.
7. **Recommended next development step:** implement and test scoped node
   identity plus useful unsupported/corrupt diagnostics before considering any
   additional historical format. Keep AROS/Scalos opcodes 10-14 as a separate
   later task.

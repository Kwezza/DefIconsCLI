# AmigaOS 3.2 compatibility regression tests

## Executive summary

**PASS** on the available host environment: the production compatibility
policy accepts 80 escaped characters, rejects every tested operand longer than
80, reports every violation without an expanded operand allocation, scans
nested records, and rejects merge inputs before destination output is changed.

**PASS** for compilation: the production 68000 executable builds with VBCC
without warnings.

**BLOCKED** for Amiga runtime and performance validation: Amigent found
`192.168.0.86`, but its control daemon refused the connection. Native editor
interaction remains **MANUAL REQUIRED**. No native-editor result is inferred
from host tests.

The current evidence supports retaining the conservative 80-character cutoff.
It does not establish 80 as a confirmed native-editor buffer limit.

## Test classifications

- **PASS**: executed and met expectations.
- **FAIL**: executed and did not meet expectations.
- **BLOCKED**: could not execute because of an external limitation.
- **NOT RUN**: prepared but not executed.
- **MANUAL REQUIRED**: requires interactive user assistance.

## Existing regression baseline

The pre-change host suite covered parser structure, all historical fixtures,
JSON losslessness, merge hierarchy and the original 79/80/81 compatibility
boundaries. The prior compatibility code retained one report and stopped
scanning when it found an incompatible operand. It also treated exactly 80 as
unsafe, contrary to the requested 79/accepted-80/rejected-81 policy.

Before the extended run, the host merge regression already verified successful
FLAC insertion, existing-record preservation and basic failure cleanup.

## Corrections made

1. Changed the comparison from `>= 80` to `> 80`.
2. Added allocation-free callback traversal for raw files, parsed databases and
   imported records.
3. Preserved the original first-report APIs for existing library users.
4. Changed host and Amiga CLI diagnostics to report every incompatible operand
   and the total count.
5. Kept parsing, JSON export, read-only access and the duplicate/unsupported
   opcode policies independent.

## Newly implemented cases

### Multiple independent violations

**PASS**. One record contained four `MATCH` clauses with escaped lengths:

- 81: 81 printable bytes;
- 100: 100 printable bytes;
- 132: 33 control bytes;
- 160: 80 quote bytes.

The scanner reported four records, preserved the correct order and returned
the first report while allowing the caller to enumerate all findings.

### Multiple types and nested traversal

**PASS**. A six-type synthetic database placed incompatible operands at:

- a top-level type;
- its first child;
- a deep descendant;
- a later sibling child;
- a following root branch.

Both raw and parsed traversals reported five violations. Parent indexes and
type indexes identified the correct owners. A valid neighbouring sibling was
examined but not rejected.

The traversal is iterative over already bounded parser records. It adds no
recursion or hierarchy path allocation.

### Multiple clauses and `OR`

**PASS**. Two independently valid 80-character clauses separated by `OR`
were accepted even though their combined escaped length was 160. This confirms
the policy is applied per operand rather than to the complete rule.

### Operand-bearing opcode coverage

The compatibility walk treats the variable operand forms for `MATCH`, `SEARCH`,
`SEARCHSKIPSPACES`, `NAMEPATTERN`, `DOSDEVICE`, `DEVICENAME`, `CONTENTS` and
`DOSTYPE` as applicable. Fixed-size operands (`FILESIZE`, `PROTECTION` and
`MINFILESIZE`) and operand-free `END`, `OR`, `ISASCII` and `MACROCLASS` actions
remain structurally validated but have no variable operand to measure.
Historical OS4.1, AROS and Scalos fixtures exercise the retained extension
opcodes; focused generated cases cover the signed-length and OR paths.

### Byte escaping

**PASS**. Each value from `0x00` through `0xff` was checked in a
length-controlled operand. The scan uses unsigned byte values:

- ordinary printable ASCII: 1;
- quote or backslash: 2;
- control character, DEL or high-bit byte: 4.

No signed `char` conversion is used for escaping. Embedded NUL, signed `-128`
and signed `127` paths are covered independently. Quote/backslash-only 40-byte
operands reach exactly 80 and pass; 41-byte equivalents are rejected.

### Read-only representation

**PASS**. Existing JSON tests continue to round-trip embedded NUL, high bytes,
`-128`, 127-byte operands, exact OS4.1 `catalog`, exact OS4.1 `country` and
all 124 sample records. JSON transport escaping remains separate from the
native compatibility length calculation.

### Rejected output protection

**PASS**. The host merge utility was tested with pre-existing output files and
`--overwrite` for:

- incompatible source database;
- incompatible imported operand;
- four incompatible imported operands;
- duplicate type name;
- unsupported opcode;
- malformed JSON.

For every rejection, destination bytes remained byte-identical, source bytes
did not change, and no merge temporary file remained. Separate tests cover
same-file aliases, live destination paths and nonexistent output creation.

### Sequential imports

**PASS**:

1. The native OS3.2 source accepted an exact-80 imported rule.
2. The produced database exported and reparsed.
3. A four-violation import was rejected.
4. The previously valid source remained byte-identical.
5. Another valid 80-character import succeeded.
6. Existing types and recognition data remained intact.

## Host results

| Check | Status | Result |
|---|---|---|
| Complete `make test` | PASS | All existing and new host tests passed |
| Historical fixture scan | PASS | Seven accepted; OS4.1 rejected for `country` at 132 |
| Host merge utility | PASS | Rebuilt and exercised |
| Exact 80 boundary | PASS | Accepted for read and merge |
| 81 boundary | PASS | Rejected with correct diagnostic |
| Multiple violations | PASS | All four reported |
| Existing output protection | PASS | Byte-identical after all tested rejections |
| Signed/byte escaping | PASS | All byte values and signed boundaries passed |
| Aggregate clause length | PASS | Independently valid clauses were not combined |

Twenty complete runs of `tests\test_compatibility.exe` took 1,326.97 ms
total, averaging 66.35 ms per process. This measures process startup, fixture
I/O, parsing, scanner checks and test output suppression; it is not a pure
scanner benchmark. The scanner itself adds one `size_t` counter and one report
on the stack, and no expanded operand allocation.

## Amiga build results

| Check | Status | Result |
|---|---|---|
| VBCC 68000 build | PASS | Completed without warnings |
| Executable size | PASS | 92,176 bytes |
| SHA-256 | PASS | `CDAB7283E8CB440B305500F0BBA3365ACEFE317F964110AA29F5EC75126A7EDE` |

The changed compatibility and import modules compiled into the production
target with the same 68000 flags as the existing executable.

## Amiga-side and native editor results

Amigent successfully resolved the supplied host address `192.168.0.86`.
Subsequent status requests failed because `amigactld` refused the connection.
No files were transferred and no live preferences path was inspected.

| Observation | Status |
|---|---|
| OS/version inventory | BLOCKED |
| DefIcons editor version | BLOCKED |
| Command-line exact-80 import | BLOCKED |
| Command-line 81 rejection | BLOCKED |
| Command-line multi-violation diagnostics | BLOCKED |
| Native editor load/display/select | MANUAL REQUIRED |
| Advanced Settings lifecycle | MANUAL REQUIRED |
| Native editor save/reload comparison | MANUAL REQUIRED |
| Amiga execution time and memory | BLOCKED |

Prepared fixtures from
`tests/generated/DefaultIconsCrashInvestigation/` remain available for the
manual matrix, especially:

- `EscapedLength-040-to-140.prefs`;
- `EscapedLength-110-to-121.prefs`;
- `EscapedLength120-NulMix.prefs`.

For manual execution, the follow-up steps in
`DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md` remain authoritative. Every
fixture must be disposable, and the live `ENV:`/`ENVARC:` preferences must not
be replaced.

## Historical fixture matrix

| Fixture | Escaped maximum | Status |
|---|---:|---|
| AmigaOS 4.0 | 42 | PASS: readable |
| AmigaOS 4.1 | 132 | PASS: readable; editing refused |
| AROS | 42 | PASS: readable |
| DefIcons 4.4 | 42 | PASS: readable |
| NewIcons V4 | 42 | PASS: readable |
| AmigaOS 3.2 | 40 | PASS: readable |
| AmigaOS 3.9 | 42 | PASS: readable |
| Scalos | 42 | PASS: readable |

## Defects discovered

- Exactly 80 escaped characters was incorrectly rejected. Corrected to accept
  the documented maximum.
- Compatibility scans stopped at the first incompatible operand. Corrected
  with a callback traversal that reports all findings while retaining bounded
  memory.

No evidence required changing the production cutoff, parser, JSON format,
hierarchy representation or duplicate-name policy.

## Reproduction

```text
make test
make all
tests\test_compatibility.exe
make test-merge
```

For the historical inventory:

```text
tests\test_rule_lengths.exe
tests\test_rule_lengths.exe --inventory
```

## Final assessment

- The guard detects every tested incompatible operand in flat and nested
  records.
- No nested recognition record escaped the iterative validation.
- Rejected host imports are demonstrably non-destructive for existing outputs.
- The shared C implementation is linked into host and Amiga paths.
- Available evidence supports retaining 80 as a conservative policy cutoff.
- No executed evidence shows that an operand at or below 80 is inherently
  unstable.
- Escaped length is the policy signal, but composition and the Advanced
  Settings lifecycle remain relevant native-editor uncertainties.
- Further native testing is required before claiming a stronger result than
  this conservative write-safety policy.
- No production cutoff change is recommended by these regressions.

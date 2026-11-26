# DefIconsCLI native INI regression report

**Date:** 26 November 2026  
**Classification:** Core native INI and official-editor compatibility
verified; broader native filesystem alias coverage remains outside this
milestone.

## 1. Executive summary

The current 0.8.0 worktree was validated on the configured WinUAE target
using one identified 68000 production executable. The complete host suite
passed. All 44 cases in the extended native regression matched, all 124
archived recognition definitions exported separately on the Amiga and
matched host output, all five insertion positions matched host bytes, and
native IMPORT, REPLACE and DELETE outputs matched established hashes.

The official AmigaOS 3.2 Default Icons editor opened the original database,
every generated positioning variant, a corrected replacement database, a
deleted database, and the exact 80-character compatibility fixture. Its
Save As/reopen round trips for the original, combined corrected workflow and
80-character fixture were byte-identical to their sources. Unsafe 128-
character content was not opened in the editor: native CHECK warned, native
IMPORT refused it, and DELETE of the incompatible leaf repaired it safely.

No crash, reset, guru, Software Failure requester or unexpected exception
occurred during the completed INI tests. One editor path-entry control attempt
created a 48-byte file after malformed Drawer text; the requester was
canceled, the error was recorded, and a correct visible-drawer navigation
then produced valid round trips. No installed preferences, recognition rules,
default icons, assignments or startup files were intentionally modified.

Result accounting for the planned core batches:

- 188 native CLI checks passed by expected outcome: 44 extended-suite cases,
  124 individual exports, 15 positioned-workflow checks and 5 operand-length
  checks.
- 0 functional failures and 0 blocked cases in those completed batches.
- 9 distinct database variants were opened by the official editor.
- 3 editor Save As/reopen round trips passed.
- Native parent replacement and broader native alias/invalid-input expansion
  remain unexecuted scope gaps rather than completed-case failures.

## 2. Tested executable identity

- Project version: 0.8.0.
- Git revision: `a62e2ee9ba3f1881baebc04f3c423a2f612d50d3`.
- Branch: `main`.
- Worktree: dirty before and after validation; source in the checked-out
  worktree, rather than the commit alone, identifies this executable.
- CPU target: Motorola 68000.
- Compiler configuration: `C:\VBCC\bin\vc.exe`, Makefile
  `+aos68k -c99 -cpu=68000 -O2 -size -Isrc`.
- Link configuration: `+aos68k -cpu=68000 -O2 -size -final -lamiga -lauto`.
- Size: 134,972 bytes.
- SHA-256:
  `78D55845E8F400F34A67EE1FF77CEB93E7CF309B7925A917993A3165A7BFB410`.
- Transfer verification: downloaded guest executable returned the same
  SHA-256.
- Reference database: `tests/fixtures/68000/deficons-124.prefs`, 2,752 bytes,
  SHA-256 `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
- Run start: 2026-11-26 09:38 UTC.
- Host build/test command completed without a production rebuild being needed;
  the Makefile dependencies were current.

## 3. Native environment identification

`amiga_status` positively identified:

- Amiga name: `WinUAE`.
- Address: `127.0.0.1`.
- OS: AmigaOS 3.2.
- Kickstart: 47.111.
- Workbench: 47.5.
- CPU/FPU: 68030 / 68882.
- Chip RAM: 2,080,768 bytes total.
- Fast RAM: 268,435,456 bytes total.
- `workbench.library`: 47.42 (2025-01-01).
- `icon.library`: 47.5 (2021-05-28).
- Official editor: `defaulticons 47.21 (22/03/25)`.
- MMU state and WinUAE JIT state were not independently exposed in this
  session and are not claimed.

The physical A600 was not contacted. No fleet-wide command was used.

## 4. Host regression baseline

`make test` completed with return code 0. It included parser, serializer,
resolver, CHECK, argument, compatibility, icon, INI and merge suites. The
current relevant host evidence includes:

- 124/124 archived recognition records reconstructed byte-for-byte.
- deterministic full and single-definition INI export.
- malformed and unsupported INI rejection.
- FIRST, LAST, BEFORE and AFTER placement.
- replacement, deletion and import/delete restoration.
- escaped-length 79, 80 and 81 boundaries plus quote, backslash, control,
  binary and signed-length cases.
- shared IMPORT/DELETE output-protection scenarios.

No host test failed.

## 5. Test methodology

The guest workspace was
`Work:DefIconsNativeINI20261126A/`, with separate `build`, `tests`,
`test-output`, `output`, `single-types`, `compat` and `editor` directories.
The source executable and source database were downloaded after transfer and
matched their host hashes.

Native commands used explicit `DATABASE` and unique output names. Existing
scripts wrote progress markers after every operation. Generated databases
were downloaded for independent host hash and INI comparison. Editor tests
used only disposable files selected through the ASL requester and only
Project/Save As, never Save or Use on installed preferences.

The main evidence is preserved under
`test-output/native-ini-20261126A/`, including the native 44-case run,
124 single-type exports, positioned outputs, editor round trips,
compatibility cases, logs and transfer copies.

## 6. Full-database export results

Three native full exports of the 124-type database all returned 0 and were
identical. Native and host bytes matched:

`079c40bf1f04094a6ccb004c6c95a4e3347300d455cd6af3b673ca7fd2421b08`

The export contained `Version=1`, `Scope=Database`, `TypeCount=124`, ordered
parents, ordered rules and no native diagnostic banners in the redirected
INI. The 125-type FLAC database also exported successfully.

**Classification: PASS.**

## 7. Single-definition export and reconstruction

All 124 type names were exported individually using the current Amiga
production executable. All 124 files:

- returned 0;
- began with `Version=1` and `Scope=Type`;
- passed the host INI validator;
- matched the equivalent host exporter output byte-for-byte.

The existing 124/124 host reconstruction suite independently proved the raw
record round trip. Native production opcodes and operands were covered by the
archived collection; the prior targeted `mp3` action stream also passed.

**Classification: PASS, 124/124.**

The reusable generator is
[`tests/generate_native_ini_all_types.py`](../tests/generate_native_ini_all_types.py).

## 8. Native INI import results

FLAC IMPORT returned 0, produced 125 types, preserved 124 existing records,
passed hierarchy/position/output verification and produced:

`18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`

That is the established host result. Invalid, truncated and missing-field INI
inputs returned 10 and created no output. The source database hash remained
unchanged.

**Classification: PASS.**

## 9. Positioned insertion results

| Position | Native placement | Host byte match | Editor observation |
|---|---|---|---|
| Default/LAST | after `wav` | PASS | `flac` after `wav` |
| FIRST | before `8svx` | PASS | `flac` first under `sound` |
| LAST | after `wav` | PASS | `flac` last under `sound` |
| BEFORE `wav` | between `voc` and `wav` | PASS | same |
| AFTER `mp2` | between `mp2` and `hsnd` | PASS | same |

Native hashes also matched host references for all five outputs. Missing
reference, foreign-parent reference, conflicting position switches and an
existing output were refused with return 10 and no output creation.

Deleting and reinserting at BEFORE restored the source ordering where the
position was explicitly specified. This confirms that default LAST is not a
general restoration mechanism.

**Classification: PASS.**

## 10. Recognition replacement results

Leaf FLAC replacement returned 0 and produced:

`6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6`

Hierarchy and position verification passed, and replacement of a missing
target returned 10 without output. The official editor opened the corrected
definition at the BEFORE position and exposed Matching Rules, offset 10 and
the binary/case-sensitive setting.

The host suite covers parent replacement, descendant preservation, length
changes and spelling preservation. Native parent replacement was not added
to this milestone and remains a future expansion.

**Classification: PASS for leaf replacement; PARTIAL for exhaustive native
replacement.**

## 11. DELETE results

Deletion of FLAC returned 0, preserved 124 records, passed hierarchy/output
verification and reproduced the original reference bytes:

`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`

Parent and missing-type deletion returned 10. The positioned script also
deleted outputs from FIRST, LAST, BEFORE and AFTER and restored 124-type
databases. The editor opened the deleted database and displayed no `flac`.

**Classification: PASS.**

## 12. Combined editing workflow

The combined disposable workflow inserted FLAC at BEFORE, replaced its
recognition bytes and produced a valid corrected database. The editor opened
and saved it as `ed-combined.prefs`; reopening showed `flac` between `voc`
and `wav`.

Source, editor output and exported INI were byte-identical:

- combined binary:
  `57f009cfba56c2ee2705b1b264051801c197d63182b3f4c3effd32dbfc3f7723`;
- combined INI:
  `cfb825ce9a9d16fd258ef52e48f5924222260637d880c0d4c6e38702abc4bac1`.

The same full INI hash was produced for the host reference.

**Classification: PASS.**

## 13. Invalid input and output protection

The 44-case native suite passed empty, truncated and malformed database
rejections; invalid TYPE; missing database; malformed/truncated/missing-field
INI; conflicting IMPORT options; missing REPLACE target; parent DELETE; and
missing DELETE target.

Native output-protection coverage did not attempt installed paths or custom
filesystem identities. This milestone therefore does not supersede the
host-complete alias suite or the outstanding native handler/link
verification.

**Classification: PARTIAL by safety-limited scope.**

## 14. Official-editor compatibility

Editor `defaulticons 47.21` opened without a crash:

- original 124-type database;
- default, FIRST, LAST, BEFORE and AFTER databases;
- corrected replacement database;
- deleted database;
- combined 125-type database;
- exact-80 escaped operand database.

Save As/reopen passed for:

- original: 2,752 bytes and original hash;
- combined corrected: 2,776 bytes and source hash;
- exact-80 fixture: 2,788 bytes and source hash.

Native CHECK parsed all three saved databases. CHECK returned 5 only for
expected icon/Default Tool warnings and unverified paths; it reported no
database structure errors. Native INI exports matched source exports
byte-for-byte.

The incorrect Drawer entry was not counted as a database failure. The
resulting 48-byte file was never used for compatibility evidence.

**Classification: PASS.**

## 15. Operand-length boundaries

Native results:

- escaped length 80: CHECK had no editor-compatibility warning; IMPORT
  succeeded and preserved 125 existing records;
- escaped length 128: CHECK warned for `crashI128`, opcode 1, and 128
  characters against the 80-character limit;
- ordinary insertion into the 128-character source returned 10 and created no
  output;
- DELETE of `crashI128` returned 0 and produced a valid 124-type repaired
  database.

Editor results:

- exact-80 `crashI080` opened;
- its long escaped operand was displayed with Advanced Settings open;
- Save As and reopen completed;
- editor output matched the source binary and INI byte-for-byte.

The 128-character database was deliberately not opened in the editor.

**Classification: PASS for the policy and safe compatible round trip.**

## 16. Stability and resource observations

The extended suite's native `Avail` snapshots showed:

- chip free: 2,064,272 bytes before and after;
- fast free: 261,818,312 before, 261,815,752 after (2,560-byte delta);
- no task count or leak attribution claim is made from that system-wide delta.

All 44 operations completed. The 124-type export batch, positioning script,
compatibility commands and editor tests completed without crash or reset.
WinUAE remained running and the provider task remained at normal waiting
state. The separate preferences GUI process exited on Project/Quit.

`amiga_screenshot` could not serialize its image result in the available MCP
catalog. Text/UI evidence and downloaded binary results were retained; no
image-based editor PASS is claimed from the failed screenshot tool.

## 17. Complete validation matrix

| Feature | Host | Native WinUAE | Editor | Notes |
|---|---|---|---|---|
| Full-database INI export | PASS | PASS | N/A | 124 and 125 types; deterministic |
| Single-definition INI export | PASS | PASS, 124/124 | N/A | Native/host bytes identical |
| Recognition reconstruction | PASS, 124/124 | Indirect via native export/host validator | N/A | Every native type validated |
| Native import | PASS | PASS | PASS | FLAC opens in hierarchy |
| Default insertion | PASS | PASS | PASS | LAST at `wav` |
| FIRST | PASS | PASS | PASS | before `8svx` |
| LAST | PASS | PASS | PASS | after `wav` |
| BEFORE | PASS | PASS | PASS | before `wav` |
| AFTER | PASS | PASS | PASS | after `mp2` and subtree |
| Leaf replacement | PASS | PASS | PASS | corrected operand visible |
| Parent replacement | PASS | NOT RUN | NOT RUN | separate native follow-up |
| Leaf deletion | PASS | PASS | PASS | FLAC absent |
| Combined workflow | PASS | PASS | PASS | byte-identical round trip |
| Malformed INI | PASS | Representative cases PASS | N/A | full native matrix remains expandible |
| Output protection | PASS | Safety-limited | N/A | no installed/custom-handler cases |
| Operand length 80 | PASS | PASS | PASS | opened, displayed, saved, reopened |
| Operand length >80 | PASS | PASS refusal/repair | NOT RUN safely | deliberate, no unsafe open |
| Editor Open | N/A | N/A | PASS, all executed variants | |
| Editor Save As/reopen | N/A | N/A | PASS, 3 representative fixtures | |
| Recognition semantic preservation | PASS | PASS | PASS | binary and INI identity |
| Source preservation | PASS | PASS | N/A | source hash unchanged |

## 18. Failures, blocked cases and unverified behavior

- No completed functional case failed.
- One initial positioning script invocation failed because that tracked
  script used CRLF; an LF-only disposable copy completed.
- One ASL Drawer control attempt used malformed retained text and produced a
  Volume Request plus a 48-byte file. It is not database compatibility
  evidence and was excluded from PASS counts.
- Parent replacement and deep hierarchy positioning beyond the archived
  fixture were not expanded natively.
- Protected logical/physical alias refusal was host-verified but not safely
  exercised natively.
- Live installed restore and recognition activation remain intentionally
  untested.
- No real-hardware claim is made.

## 19. Recommendations and outstanding work

1. Convert the tracked positioned-import script to LF or generate an LF
   transfer copy in future native automation.
2. Add a bounded native parent-replacement case and a deeper AFTER-subtree
   case to the existing 68000 script.
3. Extend native malformed-INI and safe disposable output-protection fixtures
   without touching installed preference paths.
4. Treat editor screenshot capture as optional infrastructure; retain
   downloadable database/INI evidence as the primary proof.
5. Do not retest >80 unsafe editor content unless a separate risk-approved
   plan specifically targets editor crash behavior.

No production fix is required by the results of this milestone.

## 20. Evidence locations and reproduction

Primary evidence:

- [`test-output/native-ini-20261126A/native-run/`](../test-output/native-ini-20261126A/native-run/)
- [`test-output/native-ini-20261126A/single-types/`](../test-output/native-ini-20261126A/single-types/)
- [`test-output/native-ini-20261126A/position-output/`](../test-output/native-ini-20261126A/position-output/)
- [`test-output/native-ini-20261126A/editor-output-complete/`](../test-output/native-ini-20261126A/editor-output-complete/)
- [`test-output/native-ini-20261126A/compat-output/`](../test-output/native-ini-20261126A/compat-output/)

Reproduction starts from:

```text
make test
make prepare-68000-test-fixtures
python tests\generate_native_ini_all_types.py test-output\deficons.ini test-output\all-types-export.script
Execute tests/DefIconsCLI_68000_Test.script <RUNID> MODE=EXTENDED
Execute tests/DefIconsCLI_position_test.script
```

Tracked scripts and generated evidence use explicit disposable paths. The
validation did not commit, push or publish repository changes.

# A600 runtime recognition activation investigation

Date: 3 December 2026

## 1. Executive summary

**Result: ROOT CAUSE ESTABLISHED; WINUAE ACTIVATION PASS; PHYSICAL CORRECTED-RULE
RETEST NOT TESTED.**

The Phase 2D failure was not a DefIconsCLI serialization or runtime-activation
defect. The failed `phase2dprobe` definition was stored below `ascii`, whose
`ISASCII` gate did not match the 14-byte opaque binary sample. The running
provider therefore stopped at `project` before the child rule could be reached.

The same filename pattern stored under `project` was immediately recognised as
`phase2dprobe` by the WinUAE native DefIcons provider. It remained recognised
after a clean reboot. A separate content-based rule and the established FLAC
control also activated immediately and survived reboot. No production source
change was required, and the accepted executable remained unchanged.

The original physical A600 observation is therefore explained from retained
native evidence. A corrected-rule run on the physical A600 was **NOT TESTED**
during this investigation, and the physical Workbench visual problem remains a
separate evidence gap.

## 2. Original failed test reconstruction

The original Phase 2D session event history was retained. It establishes the
following sequence:

1. `tests/fixtures/files/unknown.bin` was copied to
   `phase2d-probe.bin` in the A600 fixture drawer.
2. The sample was 14 bytes with SHA-256
   `853C7016ED4F80B3DA1B6402818CF32C043C7323E5E1547404BF54FAC1E5B73D`.
3. A portable INI definition was first drafted with `Parent=project`.
4. Before DRYRUN and IMPORT, the INI was explicitly changed to `Parent=ascii`.
5. IMPORT DRYRUN validated 125 resulting types.
6. IMPORT SAVE committed and verified both 125-type databases.
7. `INFO` found the new type below `ascii`.
8. `TEST ... EXPECT project` returned `project` immediately after import.
9. After the later physical reboot, `TEST ... EXPECT phase2dprobe` still
   returned `project`, with return code 5 and an expectation failure.

The retained session records the parent change but not a rationale for making
that change. It was not caused by automatic CLI rewriting.

## 3. Exact recognition rule definition

The persisted failed definition was:

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=phase2dprobe
Parent=ascii

[Rules]
Rule1=NAMEPATTERN,"phase2d-probe.bin"
Rule2=END
```

The 33-byte record decoded as:

```text
70 68 61 73 65 32 64 70 72 6F 62 65 00
05 70 68 61 73 65 32 64 2D 70 72 6F 62 65 2E 62 69 6E 00 00
```

It was reachable structurally at index 78 as the last `ascii` child. Both
active and persistent Phase 2D database readbacks contained the same rule.
The filename pattern was not malformed, and the rule length/termination were
valid.

## 4. Native provider and CLI recognition differences

| Layer | Original failed result |
|---|---|
| DefIconsCLI INI parser | Accepted the rule |
| DefIconsCLI database serializer | Produced a valid 125-type database |
| LIST/TREE/INFO hierarchy | Reported `phase2dprobe` below `ascii` |
| Native provider `TEST` | Returned `project` |
| Workbench generated icon | `project` artwork was consistent with native `TEST` |

Database presence is not evidence that a child rule is semantically reachable.
`TEST` uses the running native identification provider and is the recognition
verification layer used here.

## 5. Known-good control test results

The established disposable FLAC control used:

```ini
Name=flac
Parent=sound

Rule1=MATCH,10,4,664C6143
Rule2=OR
Rule3=NAMEPATTERN,"#?.flac"
Rule4=END
```

WinUAE initial classification of a synthetic `control.flac` sample was
`project`. After SAVE, the same sample was immediately identified as `flac`,
and it remained `flac` after reboot. It inherited the `sound` icon. The
synthetic sample is not claimed to be a playable or valid FLAC stream; the
filename branch was the tested control.

## 6. WinUAE reproduction results

The test target was positively reidentified as `WinUAE` at `127.0.0.1`,
AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, 68030/68882.

Before mutation, both databases were 2,752 bytes with SHA-256
`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`, and
all three disposable types were absent.

Results:

| Experiment | Immediate native result | Post-reboot result |
|---|---|---|
| Exact failed `Parent=ascii` rule, binary sample | `project` | Reproduced previously on A600; not repeated in final WinUAE pass |
| Corrected `phase2dprobe`, `Parent=project` | `phase2dprobe` | `phase2dprobe` |
| `runtimecontentprobe`, four-byte MATCH rule | `runtimecontentprobe` | `runtimecontentprobe` |
| FLAC known-good control | `flac` | `flac` |

One corrected import was attempted through `amiga_exec` and timed out with
Amigent becoming unreachable. No result was assumed: the guest was recovered,
the database was inspected, and the command was shown not to have committed.
The missing import was then run once through a managed job and returned rc 5
because of a retained empty recovery directory; the database transaction itself
was committed and verified.

## 7. Physical A600 reproduction results

Retained Phase 2D evidence is conclusive for the original failure:

- the A600 identified the exact binary sample as `project` before and after
  insertion of the `ascii` child;
- INFO simultaneously reported the `phase2dprobe` record and its `ascii`
  parent;
- the active and persistent 125-type databases survived reboot;
- a later `TEST ... EXPECT phase2dprobe` returned rc 5 because the native result
  remained `project`.

A corrected `Parent=project` rule was not run on the physical A600 in this
investigation. Per the current testing boundary, the physical A600 was not
contacted.

## 8. Recognition rule structure and ordering analysis

The 124-type source database defines `ascii` as:

```text
ISASCII
MACROCLASS
END
```

The sample bytes begin:

```text
F1 EB 9D 00 DB 8C B6 00 93 10 F2 E7 A9 00
```

They are not an ASCII sequence. The `phase2dprobe` child is therefore behind
the failed `ascii` parent predicate and is not considered by the native
hierarchical evaluator for this file.

The exact filename pattern itself is supported: existing filename-only rules
use the same opcode, and the corrected sibling below `project` matched
immediately. Sibling ordering did not cause the failure; the type was last
under `ascii`, and no earlier child could explain why a valid `project` child
was reached successfully.

## 9. Runtime database loading and activation analysis

The A600 and WinUAE tests distinguish:

- logical active database: `ENV:DefIcons.prefs`;
- logical persistent database: `ENVARC:DefIcons.prefs`;
- WinUAE physical assignments: `RAM Disk:ENV` and
  `Workbench:Prefs/Env-Archive`;
- database parser state: DefIconsCLI reads and validates the file bytes;
- provider state: `TEST` queries the running native hook.

On the tested WinUAE AmigaOS 3.2 provider, both corrected new rules and the
FLAC control were active immediately after SAVE. No additional provider reload
step, C:DefIcons restart, or interim reboot was required. Saved rules remained
active after reboot. The original failure was therefore semantic reachability,
not retention of an earlier runtime database.

## 10. Empty Workbench drawer investigation

Evidence established:

- the physical drawer path contained all fixture files;
- 14 standard `TEST` calls successfully opened and recognised those files;
- the drawer was opened;
- `Window/Show/All files` was selected;
- its icon pane remained blank in the user's observation;
- physical screenshot serialization failed with an MCP image-type error.

The blank pane did not prevent or alter the command-line `TEST` result.
`TEST` opened the same files directly through the native identification hook.
The valid WinUAE controls prove generated recognition is independent of that
physical visual state.

No evidence establishes a Workbench bug, stale-cache cause, icon placement,
windowing defect, filesystem problem, or Amigent display limitation. The
physical visual cause remains **NOT ESTABLISHED**, and no physical visual PASS
is claimed.

## 11. Established root cause

The original test combined:

- a non-ASCII opaque binary sample; and
- a filename-only recognition type below an `ISASCII` parent.

The child's exact filename could never be evaluated for that sample because
the parent predicate failed. The observed `project` result was correct for the
imported hierarchy. DefIconsCLI accepted and serialized exactly the definition
it was given.

## 12. Corrections made

No production correction was made. The test definition was corrected to:

```ini
[Type]
Name=phase2dprobe
Parent=project
```

with the same `NAMEPATTERN` rule. This WinUAE control classified the exact
original sample as `phase2dprobe`.

## 13. Filename-based recognition acceptance

**PASS on WinUAE.**

- Initial `phase2dprobe` absent: PASS.
- Initial sample result `project`: PASS.
- SAVE created and LIST/INFO reported the type: PASS.
- Native immediate result: `phase2dprobe`: PASS.
- Native result after reboot: `phase2dprobe`: PASS.
- Dedicated icon assigned and natively selected: PASS.
- Dedicated icon removed, recognition retained, inherited project icon
  selected: PASS.

## 14. Content-based recognition acceptance

**PASS on WinUAE.**

The disposable `runtimecontentprobe` definition used
`MATCH,0,4,F1EB9D00`. The sample initially resolved to `project`, then
immediately to `runtimecontentprobe` after SAVE, and remained so after reboot.

## 15. APPLY and SAVE results

SAVE was verified for the failed rule, corrected filename rule, content rule
and FLAC control. The existing Phase 2C FLAC acceptance already verified APPLY
activation and its disappearance after reboot. No new APPLY run was required
to explain or repair this issue.

Database SAVE transactions in this run returned rc 5 only for retained
empty recovery-directory cleanup warnings. Active and persistent database
updates were independently reported as verified.

## 16. Reboot persistence and runtime activation

**PASS on WinUAE** for:

- corrected filename rule;
- content rule;
- FLAC control;
- associated inherited icons.

The corrected rules were natively identified after a controlled reboot.

## 17. Effective icon association

**PASS on WinUAE.**

A dedicated icon was saved for `phase2dprobe`. Native `TEST` and `INFO`
reported it as own in both active and persistent scopes, with 16x16 artwork.
After DELETEICON SAVE, recognition remained `phase2dprobe` and both scopes
reported inherited `project`.

## 18. Relevant regression results

No production code was changed. The accepted build therefore did not require a
new host suite or recompilation for this investigation. The earlier Phase 2D
host suite, 68000 build, WinUAE regression, and physical icon-management
regression remain scoped to their documented runs.

## 19. Environment restoration

**PASS on WinUAE.**

- `phase2dprobe`, `runtimecontentprobe` and `flac` removed.
- Disposable dedicated icons absent.
- Eight test-created empty `DBK` directories removed after release.
- One icon-transaction recovery directory removed after deletion of its
  `original.info`.
- Final active and persistent databases: 2,752 bytes.
- Final active and persistent SHA-256:
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
- Both final post-restoration readbacks matched the independent baseline.
- No transaction directories remained for this run.
- Final `amiga_status` identified `WinUAE` at `127.0.0.1` and normal running
  state.

The physical A600 Phase 2D restoration remains separately documented: both
2,752-byte databases returned to
`F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`.

## 20. Final executable identity

The production executable was unchanged:

- Version: 0.9.0
- Target: stock 68000
- Size: 182,360 bytes
- SHA-256:
  `0B78406A636DA7E214D31E500A012BC21FA5F88C6F4701A9EC29838890E89A05`

## 21. Final acceptance decision

**PASS: ORIGINAL FAILURE EXPLAINED.**

**PASS: NATIVE RECOGNITION RULE ACTIVATION VERIFIED ON WINUAE.**

The corrected filename rule, a content rule, and the known-good FLAC control
all activated immediately and survived reboot. Default icon assignment and
fallback behavior also passed.

The broad completion phrase `NATIVE RECOGNITION RULE ACTIVATION VERIFIED` is
not extended to the physical A600 because the corrected rule was not rerun
there. Physical command-line retesting and physical visual drawer verification
remain **NOT TESTED**, but they no longer block identifying the original root
cause or proving DefIconsCLI/provider behavior on the verified WinUAE target.

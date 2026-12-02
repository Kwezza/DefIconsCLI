# Direct recognition database editing A600 Phase 4 acceptance

Date: 2 December 2026

## Result

**READY FOR RELEASE WITH KNOWN LIMITATIONS**

Physical-A600 acceptance completed for direct installed recognition-database
IMPORT, REPLACE and DELETE using the final 68000 Phase 2B production
executable. Controlled APPLY and SAVE changes, reboot persistence, repeated
SAVE operations, refusals, rollback behavior and full restoration passed.
The A600 was returned to its original recognition database bytes, hierarchy,
native recognition behavior, default-icon inventory and CHECK results.

The optional official preferences-editor exercise was not repeated. It remains
independently covered by historical A600/WinUAE offline database evidence but
is not part of this Phase 4 live-database pass.

## Environment and authorization

The target was positively identified before the first operation as:

- Amigent machine: `A600`.
- Address: `192.168.11.195`.
- Model: Amiga 600.
- CPU: 68040 with FPU / 68040.library loaded.
- Kickstart: 47.111.
- AmigaOS: 3.2.
- Workbench: 47.5.
- AmiGent 1.6.0, protocol 6.
- DefIcons provider: `C:DefIcons 47.9`.
- icon.library: 47.5.
- workbench.library: 47.42.
- Chip RAM: 2,080,768 bytes total.
- Fast RAM: 67,108,864 bytes total.
- Persistent volume: `Workbench:` with ample free space.
- Active `ENV:`: RAM Disk.
- Persistent `ENVARC:`:
  `Workbench:Prefs/Env-Archive`.

The user explicitly authorised this scoped Phase 4 exercise, including
installed-database APPLY/SAVE mutations, controlled reboots and restoration.
No other machine, fleet-wide command, startup file, assignment, memory write,
unrelated installed icon or unrelated preference was modified.

## Executable

The tested production executable was:

- Version: DefIconsCLI 0.8.0.
- Size: 153,184 bytes.
- SHA-256:
  `15D63ECC1DCE5E78C7FCC71606D3CAF806FA536A09C4EFAC06BD659C34755140`.

It was transferred to the unique disk-backed workspace
`Work:DefIcons-Phase4-20261202-0902`, then read back from the A600 and verified
against the local hash. No installed copy of DefIconsCLI was overwritten.

## Baseline inventory and backups

The original active and persistent databases were independently backed up to
the separate location `Work:DefIcons-Phase4-Backups-20261202-0902`, transferred
to the host, and verified:

- ENV original: 2,752 bytes, 124 types.
- ENVARC original: 2,752 bytes, 124 types.
- Both SHA-256:
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`.

The databases were byte-identical before testing.

Baseline commands passed:

- `LIST`: original 124-type hierarchy.
- `LIST FLAT`: original 124 names.
- `LIST VERBOSE`: original parent/generation/child structure.
- `CHECK VERBOSE`: zero errors, five warnings and one existing unverified tool.
- `LIST ICONS`: 53 direct icons.
- `LIST INHERITED`: 71 inherited types.

The existing CHECK warnings were the unset Default Tools for `project`,
`diskarchive`, `archive`, `install` and `anim`. The existing unverified tool
was `System:Prefs/Pointer` (DOS 218, volume not mounted). None changed.

## Controlled fixtures

The temporary leaf type was `phase4probe`, parent `sound`. Version A matched
the signature `A600P4SIG` at offset zero; Version B matched the same signature
at offset ten. Three neutral `.txt` files contained:

1. the signature at offset zero;
2. ten unrelated bytes followed by the signature;
3. neither signature.

All three identified as `ascii` before import.

## Acceptance sequence

| Requirement | Result and return code |
|---|---|
| IMPORT omitted-mode DRYRUN | PASS, RC 0; planned 124 to 125; no database change |
| IMPORT explicit DRYRUN | PASS, RC 0; no database change |
| DRYRUN byte identity | PASS; active and persistent hashes remained original |
| IMPORT APPLY Version A | PASS, RC 0; ENV 125 / 2,780 bytes, ENVARC 124 / 2,752 bytes |
| Immediate native recognition | PASS; offset-zero became `phase4probe`; other files remained `ascii` |
| Reboot after APPLY | PASS; 124-type persistent state returned and all probes were `ascii` |
| IMPORT SAVE Version A | PASS, RC 0; both scopes 125 types, 2,780 bytes and identical hash `4657AA463718ABC03B57B75D88F9CFF4EEF9FBE11DAC79BF70508558B7F491EF` |
| REPLACE DRYRUN Version B | PASS, RC 0; both databases unchanged |
| REPLACE APPLY Version B | PASS, RC 0; active offset changed to ten, persistent remained offset zero |
| Immediate corrected recognition | PASS; offset-zero returned to `ascii`; offset-ten became `phase4probe`; neither remained `ascii` |
| Reboot after REPLACE APPLY | PASS; persistent Version A returned |
| REPLACE SAVE Version B | PASS, RC 0; both scopes identical, corrected recognition persisted |
| Reboot after REPLACE SAVE | PASS; offset-ten remained `phase4probe` after restart |
| DELETE DRYRUN | PASS, RC 0; both databases unchanged |
| DELETE APPLY | PASS, RC 0; ENV 124, ENVARC 125; native match disappeared |
| Reboot after DELETE APPLY | PASS; persistent 125-type Version B returned |
| DELETE SAVE | PASS, RC 0; both scopes returned to 124 types and original bytes |
| Final reboot after DELETE SAVE | PASS; deletion persisted and baseline recognition returned |

CHECK remained structurally valid throughout. Temporary imports increased the
inherited count from 71 to 72 without changing the 53 direct icons. No new
errors or warning category appeared.

## Repeated SAVE and cleanup

Five complete `IMPORT SAVE / DELETE SAVE` cycles were performed, in addition to
the main sequence. Every one of the ten operations:

- returned RC 0;
- reported transaction commit and verification;
- changed from 124 to 125 or 125 to 124 as expected;
- preserved a valid hierarchy and the default-icon inventory;
- left both installed scopes synchronized.

No RC 5 cleanup warning occurred on the physical A600. `ENVARC:` contained no
new transaction directory before or after the exercise, and no recovery,
held-original or staged database file remained. Unlike the WinUAE cleanup
limitation, empty retained transaction directories were not observed here.

Fast RAM was 49,854,832 bytes before the five-cycle block and 49,847,528 bytes
after it, a 7,304-byte observed decrease while Amigent and Workbench remained
active. This small system-wide delta is not evidence of a DefIconsCLI leak.
The tool boundary did not expose per-command elapsed-time values; every command
completed within its 30-second execution bound.

## Invalid-command handling

All requested representative refusals returned RC 10:

- DELETE of nonexistent `phase4missing`;
- DELETE of parent `sound`;
- duplicate IMPORT of existing `phase4probe`;
- combined APPLY and SAVE switches;
- DATABASE combined with SAVE;
- malformed INI rule length.

Before and after those refusals, both installed 125-type databases remained
byte-identical at SHA-256
`4657AA463718ABC03B57B75D88F9CFF4EEF9FBE11DAC79BF70508558B7F491EF`.

## Default-icon preservation

No icon mutation command was executed. The persistent `ENVARC:Sys` tree was
downloaded after the database sequence and compared with the retained 1
December physical-A600 baseline. All 64 `def_*.info` files matched their
recorded SHA-256 values, including all 53 default icons associated with the
124 recognition types. No icon name, artwork, Default Tool or ToolType changed.

## Provider reboot observation

Some rapid Amigent-managed reboots initially reported the normal DefIcons
provider absent before the startup environment had settled. A controlled
`C:DefIcons` start restored the existing recognition provider 47.9 and allowed
native TEST verification. A later reboot started the provider normally. No
startup file was changed.

This did not affect database persistence: both APPLY discard behavior and SAVE
persistence were independently established from database bytes and native TEST
results.

## Final restoration

After the last DELETE SAVE and final reboot:

- ENV: 2,752 bytes, 124 types.
- ENVARC: 2,752 bytes, 124 types.
- Both SHA-256 matched the original:
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`.
- Original hierarchy was restored.
- All three test files returned to `ascii`.
- `phase4probe` was absent.
- CHECK returned zero errors, the original five warnings and one unverified
  path.
- No unexpected transaction or recovery file remained.
- All 64 persistent `def_*.info` hashes matched the retained baseline.

The independent verified original backups were retained on the A600 and on
the Windows host.

## Acceptance classification

| Requirement | Classification |
|---|---|
| A600 identity and environment | PASS |
| Production executable identity | PASS |
| Independent active/persistent backups | PASS |
| Controlled fixtures and baseline recognition | PASS |
| IMPORT DRYRUN/APPLY/SAVE | PASS |
| REPLACE DRYRUN/APPLY/SAVE | PASS |
| DELETE DRYRUN/APPLY/SAVE | PASS |
| Immediate native recognition | PASS |
| APPLY discard and SAVE reboot persistence | PASS |
| Five repeated IMPORT/DELETE SAVE cycles | PASS |
| Cleanup and recovery-file behavior | PASS |
| Representative invalid commands | PASS |
| Default-icon preservation | PASS |
| Final restoration and reboot | PASS |
| Official preferences-editor repeat | NOT TESTED |
| Per-command timing measurement | PARTIAL |

## Known limitations

- Exact per-command elapsed times were not exposed by the available Amigent
  execution boundary; only bounded completion under 30 seconds was verified.
- The optional official preferences-editor repeat was not performed.
- Native custom-handler alias refusal, already a separate project limitation,
  was not added to this focused physical acceptance.
- Rapid Amigent-managed reboots sometimes required a normal `C:DefIcons`
  launch before native TEST; no startup configuration change was made.

## Recommendation

**READY FOR RELEASE WITH KNOWN LIMITATIONS**

Direct recognition-database editing is demonstrated on physical A600
hardware with immediate native recognition, correct APPLY/SAVE scope behavior,
reboot persistence, repeated transactions, expected refusals and exact final
restoration. The outstanding editor/timing observations do not block the
initial release given the passing physical transaction and recognition
evidence.

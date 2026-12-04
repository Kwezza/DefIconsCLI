# Default Icon Management A600 Phase 2D Acceptance Report

Date: 3 December 2026

## 1. Executive summary

**Result: PASS WITH LIMITATIONS.**

The corrected 68000 build passed representative physical A600 icon
transactions, format handling, ToolType management, APPLY/SAVE
synchronisation, no-op handling, DELETEICON behaviour, lazy ENV handling,
reboot persistence and complete configuration restoration.

Phase 2D discovered and corrected one real A600 defect in the accepted Phase
2C build: a new persistent icon could become visible through lazy `ENV:` before
the active SAVE stage ran, causing DOS 203. The corrected active-shadow stage
recognises this state as a replacement created by its own persistent commit.
Host, WinUAE and physical A600 retests passed.

Two acceptance limitations remain:

- The native DefIcons provider continued to identify the disposable
  `phase2d-probe.bin` as `project` after a reboot even though `ENV:` and
  `ENVARC:` contained the validated 125-type database.
- Physical Workbench screenshot serialization was unavailable and the opened
  fixture drawer did not populate its icon pane. No physical visual acceptance
  claim is made.

The final default-icon result is therefore:

**PHYSICAL A600 DEFAULT-ICON ACCEPTANCE PASSED; FULL PHASE 2D ACCEPTANCE
RETAINING RUNTIME-RULE AND VISUAL LIMITATIONS.**

## 2. Physical machine identity and hardware configuration

The target was verified before every mutation phase as:

- Machine: `A600`
- Address: `192.168.11.195`
- AmigaOS: 3.2
- Kickstart: 47.111
- Workbench: 47.5
- CPU: Motorola 68040
- FPU: present
- `workbench.library`: 47.42
- `icon.library`: 47.5
- `C:DefIcons`: 47.9
- `amigentd`: 1.6.0, protocol 6
- Chip RAM: 2,080,768 bytes
- Fast RAM: 67,108,864 bytes
- Storage: `Workbench:`, `Work:`, `Games:`, `PiDisk:` and `RAM Disk:`

`ENV:` resolved to `RAM Disk:ENV`; `ENVARC:` resolved to
`Workbench:Prefs/Env-Archive`. The existing Startup-Sequence uses
`MakeLink RAM:ENV to ENVARC: FORCE`.

Evidence level: **PHYSICAL A600 NATIVE TESTED**.

## 3. Executable identity

Initial accepted Phase 2C executable:

- Version: 0.9.0
- Target: stock 68000
- Size: 182,272 bytes
- SHA-256:
  `77CE9D9FAF1F5D7DEA2ADEAD268B3C12D10429A189F476F1C412B8038C89CFAD`

Final corrected 68000 executable:

- Version: 0.9.0
- Embedded version: `DefIconsCLI 0.9 (12/02/2026)`
- Size: 182,360 bytes
- SHA-256:
  `0B78406A636DA7E214D31E500A012BC21FA5F88C6F4701A9EC29838890E89A05`

The A600 guest readback matched the corrected host binary byte-for-byte.

## 4. Initial configuration inventory

The authoritative live baseline at the start of Phase 2D was:

- 124 recognition types
- 53 dedicated persistent icons
- 71 inherited types
- Zero missing or invalid icons
- Five existing unset-tool warnings
- One existing unverified tool path
- Two existing malformed application ToolTypes in `officedocs` and `pdf`
- Active database: 2,752 bytes
- Persistent database: 2,752 bytes
- Active database SHA-256:
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`
- Persistent database SHA-256:
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`

The pre-existing two errors, five warnings and one unverified path were not
treated as Phase 2D regressions.

## 5. Backup verification

Separate guest backups and host readbacks covered:

- both recognition databases;
- 85 persistent environment files;
- all six physically materialised active environment files at baseline;
- Startup-Sequence.

All 93 backed-up files matched live readbacks byte-for-byte before mutation.
Authoritative backups are retained outside Workbench's control under
`test-output/A600-Phase2D-20261202-1610/baseline/host-backup/`.

Result: **PASS — HOST VERIFIED**.

## 6. Read-only command results

Passed on the A600:

- Version and no-argument help
- `LIST`
- `LIST ICONS`
- `LIST INHERITED`
- `INFO`
- targeted `CHECK`

Full `CHECK` completed with the known baseline findings. It took long enough to
exceed the Amigent request timeout and eventually caused an interactive
unmounted-volume requester for the existing `System:Prefs/Pointer` path; the
user cancelled it. No repeat was attempted.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**, with full-CHECK UI latency
recorded as a limitation.

## 7. Real-file recognition results

All 14 standard fixtures passed native provider recognition:

| File | Result |
|---|---|
| `empty` | `project` |
| `hello.script` | `script` |
| `mod.music` | `mod` |
| `music` | `project` |
| `music.mod` | `mod` |
| `music.txt` | `project` |
| `notes.lha` | `lharc` |
| `notes.txt` | `ascii` |
| `return-zero` | `loadmodule` |
| `signal-flags.mod` | `mod` |
| `sunrise.ilbm` | `ilbm` |
| `sunrise.jpg` | `jpeg` |
| `triangle.8svx` | `iff` |
| `unknown.bin` | `project` |

The host fixture script bit, file sizes and hashes were preserved.

Result: **PASS — RUNTIME DEFICONS VERIFIED** for all standard fixtures.

The disposable `phase2dprobe` record was accepted by the CLI and persisted in
both 2,788-byte databases, but the running provider continued to return
`project` for its exact filename after a controlled reboot. This did not
affect recognition of the 14 established fixtures. The cause had not yet been
established when Phase 2D ended.

Follow-up: the
[runtime recognition activation investigation](A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md)
established that the opaque binary sample did not pass the rule's `ascii`
parent predicate. The same filename rule below `project` activated immediately
and survived reboot on WinUAE. The corrected physical-A600 retest was not run.

## 8. Representative SETICON results

Passed:

- Classic `APPLY`
- Classic, NewIcons and Colour `SAVE`
- `REPLACE`
- `USESOURCE`
- metadata-preserving default policy
- transition from Classic to NewIcons to Colour and back to Classic
- protected NewIcons graphical metadata
- independent native `icon.library` inspection through INFO

Colour output retained the exact 598-byte `FORM ICON` extended artwork chunk
in active, persistent and post-reboot readbacks.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**.

## 9. ToolType operation results

Passed on a disposable dedicated icon:

- add and replace key/value entries;
- add standalone flag;
- disable and enable;
- delete existing entry;
- delete missing entry as no-op;
- case-insensitive exact-key matching;
- similar-key preservation (`MODE` did not alter `MODE2`);
- quoted value `VALUE=A = B C`;
- preservation of unrelated ToolTypes, Default Tool and artwork;
- refusal to delete protected `IM1` NewIcons data;
- duplicate `MODE` diagnosis;
- deliberately malformed ToolType diagnosis.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**.

## 10. CHECK and INFO results

INFO reported:

- own versus inherited scope independently;
- active/persistent metadata separately;
- Default Tool;
- bounded application ToolTypes;
- graphical NewIcons payload presence without exposing payload data;
- duplicate keys and malformed-entry presence.

CHECK correctly returned RC 10 for deliberately duplicated and malformed
disposable icons. A valid `mod` check returned RC 0 after restoration.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**.

## 11. APPLY/SAVE synchronisation results

Passed:

- APPLY changed only `ENV:`;
- persistent `ENVARC:` remained unchanged;
- SAVE synchronised both scopes;
- divergent active `MODE=FAST`/persistent state synchronised from the
  persistent effective baseline;
- unrelated temporary APPLY metadata did not become the persistent baseline;
- lazy `ENV:` materialised archived icons on access.

The initial accepted build exposed a persistent-create/active-lazy race as DOS
203. The corrected build completed the same initially-absent SAVE with RC 0 and
created/verified both destinations.

Result: **PASS — corrected build PHYSICAL A600 NATIVE TESTED**.

## 12. No-op verification

Repeated `SETTOOLTYPE ... MODE=FAST ... SAVE` reported `NO CHANGE`.

The active icon hash before and after was:

`AFE684406ABEF4E462DEBC820E5DE918340775F3DD8FE370FB2C1F293447E9CD`

The persistent icon hash before and after was:

`BA2DDD59EFE2C411C275F32F927BF4B4616D2859BBD84000EEAB9E842D8FDDF8`

Filesystem datestamps were also unchanged.

Result: **PASS — HOST VERIFIED and PHYSICAL A600 NATIVE TESTED**.

## 13. DELETEICON acceptance

Passed:

- DRYRUN made no change;
- APPLY refused while a persistent dedicated icon existed;
- SAVE removed active and persistent dedicated icons;
- repeated SAVE deletion succeeded as a no-op;
- APPLY removed an active-only disposable icon;
- deletion after lazy active materialisation removed both scopes;
- recognition type remained valid;
- fallback returned to inherited `ascii`;
- parent icon remained unchanged.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**.

## 14. Physical lazy ENV behaviour

Observed:

- after reboot, an archived dedicated icon was initially absent from physical
  `ENV:Sys`;
- INFO access materialised the active cache entry;
- APPLY changed the active entry only;
- SAVE updated and verified persistent and active scopes;
- persistent deletion prevented later dedicated retrieval;
- no bulk `ENVARC:` to `ENV:` copy was used;
- the new-persistent/lazy-active DOS 203 race was reproduced and corrected.

Result: **PASS — PHYSICAL A600 NATIVE TESTED**.

## 15. Workbench visual verification

Result: **NOT TESTED**.

`amiga_screenshot` failed with the known MCP image-serialization error. The
screen-difference fallback could capture a window, and Workbench opened the
test fixture drawer and changed it to All Files, but the drawer's icon pane
remained blank.

No claim is made for physical Classic, NewIcons or Colour normal/selected
artwork, Information-dialog metadata, or `Window/Update`.

## 16. Reboot persistence

Passed across a power interruption and two controlled physical reboots:

- saved 125-type databases survived;
- APPLY Colour artwork disappeared after reboot;
- archived NewIcons artwork reloaded;
- saved Colour artwork persisted;
- active lazy cache repopulated through access;
- persistent icon deletion did not reappear.

The disposable recognition record remained in the file, but the running
provider did not activate its matching rule, as described in section 7.

Result: **REBOOT VERIFIED** for database/icon storage and lazy icon behavior;
**RUNTIME RULE ACTIVATION LIMITATION** remains.

## 17. Real-hardware execution times

Warm Amiga-side samples on the 68040:

| Operation | Time |
|---|---:|
| LIST | 0.22 s |
| LIST VERBOSE | 0.26 s |
| INFO | 0.26 s |
| single-type CHECK | 0.38 s |
| TEST | 0.36 s |
| SETTOOLTYPE DRYRUN | 0.30 s |
| SETICON DRYRUN | 0.30 s |
| DELETEICON DRYRUN | 0.38 s |

Full CHECK exceeded a 30-second Amigent ARexx timeout, remained running, and
finished during a subsequent 146-second wait. It is recorded as an unusually
slow interactive configuration probe rather than given an exact execution
time. Mutation APPLY/SAVE timings were **NOT TESTED** separately.

## 18. Memory consumption observations

Initial totals were approximately:

- Chip free: 1,922,496 bytes
- Fast free: 49,870,776 bytes
- Total free: 51,793,272 bytes

Final totals were:

- Chip free: 1,922,496 bytes
- Fast free: 49,845,200 bytes
- Total free: 51,767,696 bytes

The small change includes materialised cache and normal system activity. No
repeated-operation leak conclusion is claimed.

## 19. Differences from WinUAE

- The physical A600 reproduced the lazy-ENV persistent-create DOS 203 race;
  the prior WinUAE acceptance did not expose it.
- Full CHECK caused a physical interactive unmounted-volume requester.
- WinUAE and the corrected A600 both passed the fixed initially-absent SAVE.
- Amiga-side operations remained below one second in representative warm
  samples except full CHECK.
- Physical visual capture was unavailable; WinUAE visual fallback had passed
  during Phase 2C.

## 20. Communication failures or recovery incidents

- The physical A600 lost power during the session. Reconnection positively
  identified the same A600. This served as an additional persistence check.
- WinUAE was initially offline at loopback. The saved profile identified it
  as `WinUAE`/`127.0.0.1`; the documented WinUAE-only restart procedure was
  used and identity was reverified.
- Full CHECK prompted for an unavailable volume and the user cancelled it.
  No command was repeated.
- WinUAE database SAVE/DELETE returned RC 5 cleanup warnings for locked
  empty DBK recovery directories. A confirmed WinUAE reboot released them and
  the exact directories were then removed.

No A600 recovery action used the WinUAE restart script.

## 21. Defects discovered

### Fixed: lazy-ENV persistent creation produced DOS 203

Initial state: active and persistent dedicated targets absent. SAVE committed
the persistent icon; the lazy ENV path then appeared. The original active
stage treated it as an unexpected existing target and refused RC 203.

Correction:

- track whether persistent creation occurred;
- remember that the active target was absent at preflight;
- permit the active shadow stage to replace this newly materialised target
  without requiring user `REPLACE`.

Host regression, stock 68000 build, WinUAE native retest and physical A600
retest passed.

### Unresolved investigation: disposable rule not activated by runtime

The database file and CLI hierarchy accepted the rule, persisted it across a
reboot, and INFO resolved its icon. The native provider still returned the old
classification. This may be a provider reload/configuration condition or a
test-rule compatibility issue; it is not classified as a DefIconsCLI
recognition-database corruption defect because all 14 established fixtures
passed and the databases round-tripped byte-identically.

## 22. Configuration restoration evidence

Mandatory restoration completed:

- disposable icon removed from `ENV:` and `ENVARC:`;
- `phase2dprobe` removed from both databases;
- active and persistent databases returned to 2,752 bytes;
- both database SHA-256 values returned to
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`;
- all 124 original types remained;
- all 85 persistent files, totaling 130,287 bytes, matched pre-test hashes;
- all Phase 2D DIC recovery directories were removed;
- no disposable default icon remained;
- pre-existing A600 recovery directories were retained.

Result: **PASS — HOST VERIFIED and PHYSICAL A600 NATIVE TESTED**.

## 23. Remaining limitations

- Physical visual checks are not completed.
- At the time of Phase 2D, runtime activation of the disposable rule was
  unresolved. The follow-up investigation explained the original result as an
  unreachable `ascii` child; corrected physical-A600 retesting remains
  unperformed.
- Full CHECK timing is infrastructure-bounded and invokes an interactive
  requester for the known unmounted `System:Prefs/Pointer`.
- Separate mutation timings and repeated-operation memory profiling were not
  completed.
- No physical fault injection, disk-full or rollback-failure stress was run.

## 24. Final executable identity

Final candidate:

- 68000 target
- 0.9.0
- 182,360 bytes
- SHA-256:
  `0B78406A636DA7E214D31E500A012BC21FA5F88C6F4701A9EC29838890E89A05`

The complete host suite passed. The focused A600 DOS 203 regression, WinUAE
retest and physical A600 retest passed. Both guest environments were restored.

## 25. Final readiness assessment

**PHYSICAL A600 DEFAULT-ICON PHASE 2: PASS**

The corrected implementation safely and correctly performs the representative
Classic/NewIcons/Colour, ToolType, APPLY, SAVE, no-op, deletion, lazy-ENV and
reboot-persistence operations on the physical A600, with complete restoration.

The broader Phase 2D request remains **PASS WITH LIMITATIONS** because runtime
activation of the newly inserted disposable rule and physical Workbench visual
acceptance were not independently established.

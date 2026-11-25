# BACKUP and RESTORE crash investigation

Investigation started: 25 November 2026

## Classification

`PARTIALLY RESOLVED`

The original native failure remains unexplained. The exact executable and the
reported offsets have been mapped, and several proposed causes have been
disproved or substantially weakened. No production correction has been made
because the available evidence does not yet identify a safe, justified fix.

## Original evidence

The original failing production executable is retained as
`build/DefIconsCLI`:

- size: 123,592 bytes;
- SHA-256:
  `AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`;
- VBCC target: `aos68k`, `68000`, C99, `-O2 -size`;
- guest: saved WinUAE target, AmigaOS 3.2, Kickstart 47.111;
- reported CPU: 68030 with 68882;
- fault: Software Failure `80000004`, illegal instruction;
- suspended task stack: 17,646 bytes in use from 32,768 bytes allocated.

The retained validation evidence is under
`test-output/amiga-68000/backup-restore-20261125A/`. The 10-cycle and 50-cycle
progress files show complete successful runs. The 300-cycle result was
described as stopping after 26 completed records, but the cycle-27 progress
file was still locked by the suspended process and was not retained in the
Windows evidence directory.

The crash task was left suspended and the emulator was not rebooted.

## Live-state preservation attempt

On this investigation pass, `amiga_status` could not reach `amigentd` or
`amigactld` at the configured local WinUAE endpoint. The current target
identity therefore could not be reconfirmed, and no guest action was attempted
after that failure. No reboot, task manipulation, memory write, file
relocking, or forced close was performed.

Because the suspended task was unavailable over Amigent, this investigation
could not recover:

- the actual exception program counter;
- the exception stack frame;
- original fault-register values;
- user/supervisor stack pointers;
- complete task stack contents;
- cycle-27 output;
- open file-handle state.

The reported stack return addresses must not be interpreted as a recovered
exception PC. They are caller evidence only.

## Exact executable and offset mapping

The production linker command was rerun with the same VBCC objects, libraries,
CPU settings, section order and relocation options, plus linker map output.
The regenerated executable was byte-for-byte identical to
`build/DefIconsCLI`: 123,592 bytes with the original SHA-256.

The map places `src/deficons_backup_amiga.c` at hunk 0 offset `+$3A70`.
Matching assembly was generated with the production VBCC frontend options.
The assembler listing maps the relevant object offsets exactly:

| Hunk 0 address | Object offset | Instruction | Source mapping |
|---:|---:|---|---|
| `+$4190` | `+$720` | `cmp.l d0,a3` immediately after `Write` returns | `write_all`, following the `Write` call |
| `+$4342` | `+$8D2` | `move.l d0,d6` immediately after `Read` returns | `output_bytes_equal`, following the verification `Read` call |

The calls use the normal `dos.library` register convention:

- `d1`: BPTR;
- `d2`: buffer;
- `d3`: length;
- `a6`: DOSBase;
- return value: `d0`.

Both offsets are plausible saved caller return addresses. They are in
different functions and do not form a single direct caller/callee pair:
`+$4190` is in `write_all`, while `+$4342` is in `output_bytes_equal`. The
second offset can be the real return address of the currently waiting task;
the first may be another frame or stale stack contents. There is no evidence
that an illegal instruction existed at either address.

## Source and assembly findings

### Verification loop

`output_bytes_equal` uses a 512-byte stack buffer. Each requested read is
limited to the lesser of 512 bytes and the remaining expected size. A
non-positive result and a result larger than the request are rejected before
the byte count is passed to `memcmp`. A separate one-byte read verifies
end-of-file. The emitted assembly implements these checks without a
size-increasing conversion in the loop.

### Write loop

`write_all` writes in bounded blocks no larger than 512 bytes and rejects a
count unequal to the exact request. No out-of-bounds pointer advance is
possible from an individual valid DOS return in this loop.

### Read sizes and signedness

The production reads use `LONG`, which is the AmigaDOS return type. Negative
errors are checked before counts are converted to `size_t`. Host fault tests
cover negative reads and short/partial writes.

### Stack

The relevant generated frames are:

- `write_all`: no large local buffer;
- `copy_file`: 512 bytes;
- `output_bytes_equal`: 516 bytes including saved state;
- `files_equal`: 1,024 bytes;
- `deficons_backup_run`: 3,116 bytes of local paths/data;

The suspended task reported 17,646 bytes used from 32,768 allocated. The
captured addresses are immediately after DOS calls, not at a crashing
instruction, and the current stack-use figure is not evidence of exhaustion.
Increasing the task stack would therefore be speculative and is not a valid
correction.

### Resource lifetime

The host backend covered all implemented file states: allocation, open, read,
write, flush, close, rename, delete, fault cleanup and rollback. The stress
harness launches a fresh DefIconsCLI process for every BACKUP and RESTORE.
Consequently, a process-local C allocation leak is less likely across cycles,
but the evidence does not exclude leaked DOS/system resources or shared-memory
corruption outside the child.

The exact guest resource comparisons before and after the crash remain
outstanding.

## Host validation

The existing host suite still reports 39/39 focused scenarios. In this
investigation, the complete focused executable was run 100 consecutive times:
3,900 scenario executions total, with zero failures.

An AddressSanitizer/UBSan rerun could not be performed because the installed
MinGW linker lacks the `libasan` and `libubsan` runtime libraries. This is a
toolchain limitation, not a test result.

## Hypotheses

| Hypothesis | Assessment | Evidence |
|---|---|---|
| Illegal opcode at hunk `+$4342` | Disproved for the retained binary | Exact bytes begin `move.l d0,d6` |
| Illegal opcode at hunk `+$4190` | Disproved for the retained binary | Exact bytes begin `cmp.l d0,a3` |
| Allocated stack exhausted | Unsupported | 17,646 of 32,768 bytes used; relevant read frame is 516 bytes |
| Unbounded native read/write | Unsupported | Requests are capped at 512 bytes and signed results are checked |
| Process-local heap leak detectable by host scenarios | Not observed | 100 complete focused-suite runs passed |
| Persistent DOS/OS resource leak | Unresolved | Requires live task/library/memory comparison |
| Register or shared-memory corruption elsewhere | Unresolved | Original PC/registers/exception frame unavailable |
| Exact guest trigger attributable solely to stress harness | Unresolved | Cycle log was locked and guest state could not be inspected |

## Correctness changes

No production source change has been made. Changing the read loop, disabling
verification, adding delays, allocating a larger task stack, or modifying the
Workbench guard would not follow from the preserved evidence and could hide
the defect.

The stress ARexx harness now records a persistent marker before and after each
BACKUP, RESTORE and cleanup phase. This narrows the failing operation in a
future controlled run without changing DefIconsCLI behavior.

## Required controlled reproduction

Once the current suspended state has been preserved by an authorized
maintainer and the WinUAE target can be positively identified again:

1. save the existing requester, task, screen, cycle file and debug evidence;
2. obtain a clean AmigaOS 3.2 WinUAE boot;
3. verify the production SHA-256 on the guest;
4. run BACKUP-only, RESTORE-only and alternating workflows separately;
5. preserve a phase marker before and after every command;
6. stop after the first recurrence and capture the actual fault PC, registers,
   exception frame and task stack before restarting;
7. compare tasks, ports, open libraries and memory at controlled intervals;
8. rerun the original 300-cycle workflow twice only after the exact operation
   has been isolated.

## Remaining work

- Recover live task/debugger state if Amigent connectivity is restored.
- Capture the actual fault PC and exception frame if the crash recurs.
- Complete BACKUP-only and RESTORE-only native stress tests.
- Complete distinct-original dual-destination native rollback.
- Complete resource comparison after an extended clean run.
- Complete write-protection and physical alias tests.
- Run the official preferences-editor compatibility checks.
- Verify the final correction with 10, 50, 300 and 1,000 cycles.

Do not classify the defect as fixed until a root cause is identified and the
corrected exact executable passes the mandatory native progression.

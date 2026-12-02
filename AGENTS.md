AmigaDOS assignment safety

When investigating AmigaDOS assignments:

Use Assign without arguments to list all assignments.

Use Assign <name>: EXISTS to check an individual assignment.

Never use Assign <name>: alone for inspection, as this removes the assignment.

Never modify ENV:, ENVARC:, SYS:, LIBS:, DEVS: or other system assignments without explicit authorisation.

Treat AmigaShell commands as potentially state-changing even when they appear to be queries.

Run potentially destructive diagnostic commands only after reviewing their AmigaDOS semantics.

Preserve Amigent execution history when investigating filesystem or assignment failures.

Add human readble comments to code as you write it.

## Amigent development and hardware testing

WinUAE remains the default development and regression target. The configured
local target is Amigent 1.4.0 protocol 6 at
`127.0.0.1:6801`, using the WinUAE profile and WinUAE GDB at
`127.0.0.1:2345`. The expected emulator is a 68030 with 2 MB chip RAM,
256 MB fast RAM, Kickstart 47.111, and MMU disabled. TLS and key
authentication are not required for this local emulator.

The physical A600 is registered separately. It may be accessed only when the
user explicitly authorises physical-hardware testing and identifies the
permitted operations. Before any operation, use `amiga_status` and verify that
the selected machine's returned name and address match the authorised target.
Stop and ask if the identity does not match. Never run an unauthorised
fleet-wide operation.

Read [docs/AMIGENT_1_4_TESTING_PLAN.md](docs/AMIGENT_1_4_TESTING_PLAN.md)
before Amiga integration work. Amigent 1.4 release-note features include
loaded-object inventory, task/stack inspection, memory/disassembly, state
comparison, jobs/live output, screen comparison, and WinUAE GDB/checkpoints.
Relevant MCP actions include `amiga_status`, `amiga_loaded`, `amiga_tasks`,
`amiga_task`, `amiga_exec`, `amiga_memory`, `amiga_state`, `amiga_job`,
`amiga_jobs`, `amiga_job_output`, `amiga_screens`, `amiga_screenshot`,
`amiga_screen_diff`, and `amiga_emulator`. Tool exposure varies by session:
discover the active inventory and record which actions returned results.
Transport errors or a changed catalog mean an action was not verified; do not
keep invoking stale tool references. Do not present release-note features or
user-reported manual results as independently verified tool calls. The current
session's successful checks and unresolved actions are in the testing plan.
Before other Amigent actions, check the returned machine identity with
`amiga_status`; it must match the machine authorised for the current task
(WinUAE for ordinary development, or the explicitly named physical machine for
an approved hardware test). Stop and ask rather than proceeding based only on
matching CPU or Kickstart details.

Ordinary development uses read-only diagnostics or writes to a new, verified-
disposable `RAM:` path. A documented acceptance plan may explicitly authorise
controlled changes to installed DefIcons recognition databases. Before such
testing, create and independently verify separate backups of the active and
persistent databases, define restoration and reboot steps, and stop if either
original state cannot be reliably recovered. Never modify startup files or
memory, and do not expand installed-database or icon access beyond the
authorised scope. Resume the emulated CPU after any debugger operation and
verify it is running. Do not create or restore whole-machine checkpoints until
the tool's file and disk-state semantics have been confirmed.

Latest WinUAE retest: GDB status/register reads worked, but memory reads
returned the same status-JSON structure at different addresses. Whole-machine
save failed with a GDB packet error and left status `stopped (E16)`; explicit
resume and a final status check returned `running`. Treat GDB memory reads and
checkpoint saves as unreliable until retested; after any GDB error, check
status and resume if needed.

## Project status maintenance

`docs/PROJECT_STATUS.md` is a living description of the current authoritative
project state, not an append-only development diary. When completing a
milestone, update the affected existing sections and revise or remove
superseded statements instead of merely appending new information.

Check for contradictions in command references, architecture, safety
contracts, validation results, and known limitations. Move historical
results and resolved defects to appropriate test reports, investigations,
archives, or changelog entries. Never transfer historical validation to a
newer implementation without supporting evidence.

Verify documented command syntax against production source, keep outstanding
issues and unverified behavior accurate, and perform a documentation
consistency review before declaring a milestone complete. Do not modify
production behavior merely to reconcile documentation.
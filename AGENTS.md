AmigaDOS assignment safety

When investigating AmigaDOS assignments:

Use Assign without arguments to list all assignments.

Use Assign <name>: EXISTS to check an individual assignment.

Never use Assign <name>: alone for inspection, as this removes the assignment.

Never modify ENV:, ENVARC:, SYS:, LIBS:, DEVS: or other system assignments without explicit authorisation.

Treat AmigaShell commands as potentially state-changing even when they appear to be queries.

Run potentially destructive diagnostic commands only after reviewing their AmigaDOS semantics.

Preserve Amigent execution history when investigating filesystem or assignment failures.
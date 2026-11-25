/* Native BACKUP/RESTORE process stress for DefIconsCLI. */

PARSE ARG root cycles
OPTIONS RESULTS
root = STRIP(root, 'B', '"')
root = STRIP(root, 'B', "'")
cycles = STRIP(cycles)

log = root || '/stress-progress-' || cycles || '.log'
IF ~Open('stresslog', log, 'W') THEN DO
    SAY 'Cannot create stress log' log
    EXIT 20
END

SAY 'stress cycles=' || cycles 'root=' || root
CALL WriteLn 'stresslog', 'cycles=' || cycles

ADDRESS COMMAND 'Copy "tests/DefIconsSetting" "' || root || '/Loops/original.prefs"'
IF RC ~= 0 THEN DO
    CALL WriteLn 'stresslog', 'initial-copy-failed rc=' || RC
    EXIT 20
END
ADDRESS COMMAND 'Copy "tests/fixtures/68000/deficons-125-flac.prefs" "' || root || '/Loops/destination.prefs"'
IF RC ~= 0 THEN DO
    CALL WriteLn 'stresslog', 'destination-copy-failed rc=' || RC
    EXIT 20
END

DO cycle = 1 TO cycles
    cycle_text = RIGHT('000' || cycle, 3)
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'BEGIN'
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'CLEANUP BEGIN'
    ADDRESS COMMAND 'Delete "' || root || '/Loops/backup.prefs" QUIET'
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'CLEANUP END RC=' || RC

    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'BACKUP BEGIN'
    ADDRESS COMMAND 'build/DefIconsCLI BACKUP FILE="' || root || '/Loops/backup.prefs" DATABASE="' || root || '/Loops/original.prefs"'
    backup_rc = RC
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'BACKUP END RC=' || backup_rc

    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'RESTORE BEGIN'
    ADDRESS COMMAND 'build/DefIconsCLI RESTORE FILE="' || root || '/Loops/backup.prefs" DATABASE="' || root || '/Loops/destination.prefs"'
    restore_rc = RC
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'RESTORE END RC=' || restore_rc
    CALL WriteLn 'stresslog', 'cycle=' || cycle 'backup-rc=' || backup_rc 'restore-rc=' || restore_rc
    IF backup_rc ~= 0 | restore_rc ~= 0 THEN DO
        CALL Close 'stresslog'
        SAY 'stress failed at cycle' cycle
        EXIT 10
    END
    CALL WriteLn 'stresslog', 'CYCLE' cycle_text 'COMPLETE'
END

CALL Close 'stresslog'
SAY 'stress completed cycles=' || cycles
EXIT 0

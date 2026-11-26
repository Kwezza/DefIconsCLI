/* External process repetition for native component diagnostics. */

PARSE ARG root diagnostic iterations
OPTIONS RESULTS
root = STRIP(root, 'B', '"')
diagnostic = STRIP(diagnostic)
iterations = STRIP(iterations)

IF DATATYPE(iterations, 'W') = 0 | iterations < 1 THEN DO
    SAY 'Usage: RX ExternalDiagnostics.rexx ROOT DIAGNOSTIC ITERATIONS'
    EXIT 10
END

log = root || '/external-' || diagnostic || '.progress'
IF ~Open('external_log', log, 'W') THEN DO
    SAY 'Cannot create external progress log' log
    EXIT 20
END

CALL WriteLn 'external_log', 'DIAGNOSTIC' diagnostic
CALL WriteLn 'external_log', 'ITERATIONS' iterations
DO iteration = 1 TO iterations
    CALL WriteLn 'external_log', 'ITERATION' iteration 'BEGIN'
    IF UPPER(diagnostic) = 'TESTEMPTY' THEN
        ADDRESS COMMAND '"' || root || '/' || diagnostic || '"'
    ELSE
        ADDRESS COMMAND '"' || root || '/' || diagnostic || '" "' || root || '" 1'
    command_rc = RC
    CALL WriteLn 'external_log', 'ITERATION' iteration 'END RC=' || command_rc
    IF command_rc ~= 0 THEN DO
        CALL Close 'external_log'
        EXIT 20
    END
END

CALL Close 'external_log'
EXIT 0

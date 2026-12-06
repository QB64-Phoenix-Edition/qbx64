$CONSOLE:ONLY
OPTION _EXPLICIT

DIM tmpFile AS STRING
$IF WIN THEN
    tmpFile = "qbx_shell_test.tmp"
    SHELL "echo shell_dontwait > qbx_shell_test.tmp", _DONTWAIT
$ELSE
    tmpFile = "/tmp/qbx_shell_test.txt"
    SHELL "echo shell_dontwait > /tmp/qbx_shell_test.txt", _DONTWAIT
$END IF

DIM tries AS LONG
DO WHILE NOT _FILEEXISTS(tmpFile) AND tries < 60
    _DELAY 0.05
    tries = tries + 1
LOOP

IF NOT _FILEEXISTS(tmpFile) THEN
    _ECHO "FAIL missing output"
    SYSTEM 1
END IF

DIM fh AS LONG: fh = FREEFILE
DIM lineText AS STRING
OPEN tmpFile FOR INPUT AS #fh
IF NOT EOF(fh) THEN LINE INPUT #fh, lineText
CLOSE #fh
KILL tmpFile

IF INSTR(lineText, "shell_dontwait") > 0 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL unexpected content: "; lineText
END IF
SYSTEM

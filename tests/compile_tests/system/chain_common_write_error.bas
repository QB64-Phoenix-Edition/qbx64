$CONSOLE:ONLY
OPTION _EXPLICIT

$IF WIN THEN
    DECLARE CUSTOMTYPE LIBRARY
        FUNCTION GetCurrentProcessId~& ()
    END DECLARE
$ELSE
    DECLARE LIBRARY "./chain_common_write_error_posix"
        FUNCTION getpid& ()
    END DECLARE
$END IF

COMMON savedValue AS LONG
IF COMMAND$(1) = "receiver" THEN
    _ECHO "Child received ["; savedValue; "]"
    RMDIR ENVIRON$("QBX_CHAIN_TEST_DIR")
    SYSTEM
END IF

DIM processId AS _UNSIGNED LONG
DIM separator AS STRING
$IF WIN THEN
    processId = GetCurrentProcessId~&()
    separator = "\"
$ELSE
    processId = getpid&()
    separator = "/"
$END IF

DIM processIdText AS STRING, testDir AS STRING, blockedPath AS STRING, openPath AS STRING
processIdText = LTRIM$(STR$(processId))
testDir = _DIR$("TEMP") + "qbx_chain_write_error_" + processIdText
MKDIR testDir
ENVIRON "QBX_CHAIN_TEST_DIR=" + testDir
ENVIRON "TMP=" + testDir
ENVIRON "TEMP=" + testDir
ENVIRON "TMPDIR=" + testDir

' Occupy the first snapshot path with a directory so opening it for writing fails.
blockedPath = testDir + separator + "qbx_common_" + processIdText + "_0.bin"
MKDIR blockedPath
openPath = testDir + separator + "caller.bin"
savedValue = 42
OPEN openPath FOR BINARY AS #1
PUT #1, 1, savedValue

DIM fileValue AS LONG
ON ERROR GOTO SnapshotFailed
CHAIN COMMAND$(0), "receiver"
SYSTEM 1

SnapshotFailed:
IF ERR <> 70 AND ERR <> 75 THEN
    _ECHO "Unexpected error ["; ERR; "]"
    SYSTEM 1
END IF
GET #1, 1, fileValue
_ECHO "Caller kept ["; savedValue; fileValue; "]"
CLOSE #1
KILL openPath
RMDIR blockedPath
RESUME

$CONSOLE:ONLY
OPTION _EXPLICIT

ON ERROR GOTO test_failed

CHDIR _STARTDIR$

_ECHO "Creating directory temp_dir"
MKDIR "temp_dir"

_ECHO "Changing to directory temp_dir"
CHDIR "temp_dir"

_ECHO "Changing to parent directory"
CHDIR ".."

_ECHO "Renaming temp_dir to dummy_dir"
NAME "temp_dir" AS "dummy_dir"

_ECHO "_DIREXISTS(dummy_dir):"; _DIREXISTS("./dummy_dir")

_ECHO "Creating a temporary file inside dummy_dir"
DIM fileName AS STRING: fileName = CreateDummyFile("./dummy_dir/", ".tmp")

_ECHO "_FILEEXISTS(fileName):"; _FILEEXISTS(fileName)

_ECHO "Deleting fileName"
KILL fileName

_ECHO "Creating 10 dummy files inside dummy_dir"
DIM i AS LONG: FOR i = 0 TO 9
    fileName = CreateDummyFile("./dummy_dir/", ".tmp")
NEXT i

' Start _FILES$ test
CHDIR "dummy_dir"

fileName = CreateDummyFile("./", "")

i = 0
DIM dirEntry AS STRING: dirEntry = _FILES$("") ' should count 13 entries

DO WHILE LEN(dirEntry) > 0
    i = i + 1

    dirEntry = _FILES$
LOOP

_ECHO "Counted"; i; "entries."

i = 0
dirEntry = _FILES$("*.*") ' should count 12 entries

DO WHILE LEN(dirEntry) > 0
    i = i + 1

    dirEntry = _FILES$
LOOP

_ECHO "Counted"; i; "entries."

KILL fileName

CHDIR ".."
' End _FILES$ test

_ECHO "Deleting all 10 dummy files"
KILL "./dummy_dir/*.tmp"

_ECHO "Deleting dummy_dir"
RMDIR "dummy_dir"

SYSTEM

test_failed:
_ECHO "Test failed!"
SYSTEM 1


FUNCTION CreateDummyFile$ (directory AS STRING, extension AS STRING)
    DO
        DIM fileName AS STRING: fileName = directory + LTRIM$(STR$(INT(100! * (TIMER + RND)))) + extension
    LOOP WHILE _FILEEXISTS(fileName)

    DIM h AS LONG: h = FREEFILE

    OPEN fileName FOR OUTPUT AS h
    PRINT #h, "Delete me!"
    CLOSE h

    CreateDummyFile = fileName
END FUNCTION

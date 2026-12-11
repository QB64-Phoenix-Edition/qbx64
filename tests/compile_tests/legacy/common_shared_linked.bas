$CONSOLE:ONLY
OPTION _EXPLICIT

DECLARE SUB UpdateCommon ()
DECLARE SUB StaticShadow ()
DECLARE SUB ParameterShadow (BYVAL readyFlag AS LONG)
DECLARE FUNCTION ReadCommon& ()

TYPE PayloadRecord
    countValue AS LONG
END TYPE

DIM fixedValues(-2 TO 0) AS INTEGER
COMMON SHARED total AS LONG, readyFlag&
COMMON SHARED /PayloadBlock/ payload AS PayloadRecord, values() AS LONG
COMMON SHARED /FixedBlock/ fixedValues() AS INTEGER
COMMON /PrivateBlock/ manualValue AS LONG

total = 5
readyFlag& = 6
payload.countValue = 7
REDIM values(1 TO 3) AS LONG
values(1) = 8
fixedValues(-2) = 9
manualValue = 10

UpdateCommon
_ECHO "Main ["; total; readyFlag&; payload.countValue; values(1); fixedValues(-2); manualValue; "]"
_ECHO "Function " + LTRIM$(STR$(ReadCommon&()))
StaticShadow
StaticShadow
ParameterShadow 30&
_ECHO "Globals ["; total; readyFlag&; "]"
SYSTEM

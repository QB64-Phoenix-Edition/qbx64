$CONSOLE:ONLY
OPTION _EXPLICIT

DECLARE SUB UpdateSlots ()
DECLARE SUB SetHelperState (BYVAL value AS LONG)
DECLARE FUNCTION HelperState& ()

TYPE MainItem
    countValue AS LONG
    title AS STRING
END TYPE

DIM fixedValues(1 TO 2, -1 TO 1) AS INTEGER
COMMON SHARED / Pair / firstValue AS LONG
'$INCLUDE: 'common_positional_slots.bi'
COMMON SHARED blankValue AS LONG, blankTail AS STRING
COMMON SHARED / Payload / fixedValues() AS INTEGER, buffer(2) AS INTEGER, entry AS MainItem
COMMON / __BLANK / distinctValue AS LONG
COMMON / ___BLANK / thirdValue AS LONG

firstValue = 10
secondValue = 20
blankValue = 7
blankTail = "kept"
distinctValue = 8
thirdValue = 9
fixedValues(2, -1) = 11
fixedValues(1, 0) = 22
REDIM buffer(1 TO 2, 1 TO 3)
buffer(1, 1) = 12
entry.countValue = 13
entry.title = "item"

UpdateSlots
_ECHO "Main ["; firstValue; secondValue; namedTail; blankValue; distinctValue; thirdValue; fixedValues(1, 0); UBOUND(buffer, 2); buffer(1, 4); entry.countValue; "]"
_ECHO blankTail + " " + entry.title

SetHelperState 42
CLEAR
_ECHO "CLEAR ["; HelperState&(); firstValue; fixedValues(1, 0); "]"
SetHelperState 43
RUN 100

100 _ECHO "RUN ["; HelperState&(); "]"
SYSTEM

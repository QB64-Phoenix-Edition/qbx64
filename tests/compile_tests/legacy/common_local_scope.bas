$CONSOLE:ONLY
$DYNAMIC

COMMON scalarValue&, itemValues&()
COMMON SHARED sharedValue AS LONG

scalarValue& = 5
REDIM itemValues&(0 TO 3)
itemValues&(1) = 6
sharedValue = 7
ChangeLocals
_ECHO "Module ["; scalarValue&; itemValues&(1); sharedValue; "]"
SYSTEM

SUB ChangeLocals
    _ECHO "Locals ["; scalarValue&; itemValues&(1); "]"
    scalarValue& = 8
    itemValues&(1) = 9
    sharedValue = sharedValue + 1
    _ECHO "Changed ["; scalarValue&; itemValues&(1); "]"
END SUB

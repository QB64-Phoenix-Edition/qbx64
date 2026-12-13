$CONSOLE:ONLY

DIM signedSmall AS INTEGER, unsignedSmall AS _UNSIGNED INTEGER
DIM signedWide AS LONG, unsignedWide AS _UNSIGNED LONG
DIM smallFloat AS SINGLE, offsetValue AS _OFFSET
DIM wideBits AS _UNSIGNED _BIT * 40
DIM fixedText AS STRING * 4, longerText AS STRING * 6
DIM variableText AS STRING, result AS STRING
signedSmall = -1: unsignedSmall = 2
signedWide = -1: unsignedWide = 2
smallFloat = 3.125: offsetValue = 42
wideBits = 1099511627775~&&

IF LEN(_IIF(-1, signedSmall, signedSmall)) <> LEN(INTEGER) THEN SYSTEM 1
IF LEN(_IIF(-1, 1.5#, 2)) <> LEN(DOUBLE) THEN SYSTEM 1
IF LEN(_IIF(0, 2, 1.5#)) <> LEN(DOUBLE) THEN SYSTEM 1
_ECHO "double " + LTRIM$(STR$(_IIF(-1, 1.5#, Unselected%())))
_ECHO "reversed " + LTRIM$(STR$(_IIF(0, Unselected%(), 1.5#)))

IF LEN(_IIF(-1, signedSmall, unsignedSmall)) <> LEN(LONG) THEN SYSTEM 1
IF _IIF(-1, signedSmall, unsignedSmall) <> -1 THEN SYSTEM 1
IF _IIF(0, unsignedSmall, signedSmall) <> -1 THEN SYSTEM 1
IF _IIF(-1, signedWide, unsignedWide) <> &HFFFFFFFF~& THEN SYSTEM 1
IF _IIF(0, unsignedWide, signedWide) <> &HFFFFFFFF~& THEN SYSTEM 1
IF LEN(_IIF(-1, wideBits, signedSmall)) <> LEN(_UNSIGNED _INTEGER64) THEN SYSTEM 1
IF _IIF(-1, wideBits, signedSmall) <> 1099511627775~&& THEN SYSTEM 1
IF LEN(_IIF(-1, smallFloat, offsetValue)) <> LEN(SINGLE) THEN SYSTEM 1
_ECHO "single " + LTRIM$(STR$(_IIF(-1, smallFloat, offsetValue)))

fixedText = "ab": longerText = "xyz": variableText = "variable"
result = _IIF(-1, fixedText, variableText)
_ECHO "[" + result + "]"
result = _IIF(-1, variableText, fixedText)
_ECHO "[" + result + "]"
result = _IIF(0, fixedText, longerText)
_ECHO "[" + result + "]"
SYSTEM

FUNCTION Unselected%
    SYSTEM 1
END FUNCTION

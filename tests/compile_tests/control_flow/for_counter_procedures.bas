$CONSOLE:ONLY
OPTION _EXPLICIT

DIM SHARED sharedIndex AS INTEGER
DIM exportedIndex AS INTEGER, argumentIndex AS INTEGER, moduleFnIndex AS INTEGER
DIM result AS INTEGER

DEF FNLoop%
    DIM loopTotal AS INTEGER
    FOR moduleFnIndex% = 1 TO 2
        loopTotal = loopTotal + moduleFnIndex%
    NEXT moduleFnIndex
    FNLoop% = loopTotal
END DEF

RunLocal
RunShared
_ECHO "Shared " + LTRIM$(STR$(sharedIndex)) + " " + LTRIM$(STR$(exportedIndex))
RunByRef argumentIndex
_ECHO "BYREF " + LTRIM$(STR$(argumentIndex))
result = FNLoop%
_ECHO "DEF FN " + LTRIM$(STR$(result)) + " " + LTRIM$(STR$(moduleFnIndex))
SYSTEM

SUB RunLocal
    DIM localIndex AS INTEGER
    FOR localIndex% = 1 TO 2
    NEXT
    _ECHO "Local " + LTRIM$(STR$(localIndex))
END SUB

SUB RunShared
    SHARED exportedIndex AS INTEGER
    FOR sharedIndex% = 1 TO 2
    NEXT sharedIndex
    FOR exportedIndex% = 1 TO 2
    NEXT exportedIndex
END SUB

SUB RunByRef (BYREF argIndex AS INTEGER)
    FOR argIndex% = 1 TO 2
    NEXT argIndex
END SUB

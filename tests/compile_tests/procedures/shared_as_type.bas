$CONSOLE:ONLY
TYPE Point2D
    x AS LONG
    y AS LONG
END TYPE

DIM SHARED GlobalPt AS Point2D
REDIM GlobalArr(0) AS _UNSIGNED INTEGER

CALL InitVars
CALL MutateVars

_ECHO "X=" + STR$(GlobalPt.x) + " Y=" + STR$(GlobalPt.y) + " UB=" + STR$(UBOUND(GlobalArr)) + " VAL=" + STR$(GlobalArr(1))
SYSTEM

SUB InitVars
    SHARED AS _UNSIGNED INTEGER GlobalArr()
    SHARED GlobalPt AS Point2D
    SHARED AS LONG ExtraA, ExtraB

    GlobalPt.x = 100
    GlobalPt.y = 200
    ExtraA = 42
    ExtraB = 99
    REDIM GlobalArr(1 TO 3) AS _UNSIGNED INTEGER
    GlobalArr(1) = 12345
END SUB

SUB MutateVars
    SHARED GlobalPt AS Point2D
    SHARED GlobalArr() AS _UNSIGNED INTEGER
    SHARED AS LONG ExtraA, ExtraB

    GlobalPt.x = GlobalPt.x + ExtraA
    GlobalPt.y = GlobalPt.y + ExtraB
    GlobalArr(1) = GlobalArr(1) + 1
END SUB

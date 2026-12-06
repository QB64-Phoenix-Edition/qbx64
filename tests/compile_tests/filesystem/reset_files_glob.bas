$CONSOLE:ONLY
OPTION _EXPLICIT
CHDIR _STARTDIR$
DIM dirName AS STRING: dirName = "tmp_glob_reset_test"
IF NOT _DIREXISTS(dirName) THEN MKDIR dirName
CHDIR dirName

DIM f1 AS LONG: f1 = FREEFILE
OPEN "alpha_1.dat" FOR OUTPUT AS #f1
PRINT #f1, "one"
DIM f2 AS LONG: f2 = FREEFILE
OPEN "alpha_2.dat" FOR OUTPUT AS #f2
PRINT #f2, "two"
DIM f3 AS LONG: f3 = FREEFILE
OPEN "beta_10.dat" FOR OUTPUT AS #f3
PRINT #f3, "three"

_ECHO "before_reset=" + LTRIM$(STR$(FREEFILE))
RESET
_ECHO "after_reset=" + LTRIM$(STR$(FREEFILE))

DIM cntStar AS LONG: cntStar = 0
DIM e AS STRING: e = _FILES$("alpha_*.dat")
DO WHILE LEN(e) > 0
    cntStar = cntStar + 1
    e = _FILES$
LOOP

DIM cntQ AS LONG: cntQ = 0
e = _FILES$("alpha_?.dat")
DO WHILE LEN(e) > 0
    cntQ = cntQ + 1
    e = _FILES$
LOOP

DIM cntExact AS LONG: cntExact = 0
e = _FILES$("beta_??.dat")
DO WHILE LEN(e) > 0
    cntExact = cntExact + 1
    e = _FILES$
LOOP

_ECHO "star=" + LTRIM$(STR$(cntStar)) + " q=" + LTRIM$(STR$(cntQ)) + " exact=" + LTRIM$(STR$(cntExact))

KILL "alpha_1.dat"
KILL "alpha_2.dat"
KILL "beta_10.dat"
CHDIR ".."
RMDIR dirName
SYSTEM

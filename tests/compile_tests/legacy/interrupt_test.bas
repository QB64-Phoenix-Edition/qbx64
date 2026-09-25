$CONSOLE:ONLY
' INTERRUPT and INTERRUPTX are legacy DOS procedures available by including qb.bi.
' In QBX64 they throw runtime error 80 (Feature removed) when executed.
'$INCLUDE: 'qb.bi'

ON ERROR GOTO Handler

DIM trappedCount AS INTEGER
trappedCount = 0

DIM inregs AS RegType, outregs AS RegType
DIM inregsX AS RegTypeX, outregsX AS RegTypeX

CALL INTERRUPT(33, inregs, outregs)
INTERRUPT 33, inregs, outregs
CALL INTERRUPTX(33, inregsX, outregsX)
INTERRUPTX 33, inregsX, outregsX

IF trappedCount = 4 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL: trapped "; trappedCount; " times instead of 4"
END IF
SYSTEM

Handler:
IF ERR = 80 AND _ERRORMESSAGE$ = "Feature removed" THEN
    trappedCount = trappedCount + 1
    RESUME NEXT
END IF
_ECHO "Unexpected error:"; ERR; _ERRORMESSAGE$
SYSTEM 1

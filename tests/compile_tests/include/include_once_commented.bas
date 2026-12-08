$CONSOLE:ONLY
DIM onceCount AS LONG
'$INCLUDE: 'include_once_commented.bm'
REM $INCLUDE: 'include_once_commented.bm'
IF onceCount = 2 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL"; onceCount
END IF
SYSTEM

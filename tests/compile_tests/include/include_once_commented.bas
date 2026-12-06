$CONSOLE:ONLY
'$INCLUDE: 'include_once_commented.bm'
'$INCLUDE: 'include_once_commented.bm'
IF onceCount = 1 THEN
    _ECHO "PASS"
ELSE
    _ECHO "FAIL"; onceCount
END IF
SYSTEM

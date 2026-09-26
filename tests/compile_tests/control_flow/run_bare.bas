c$ = ENVIRON$("QBX_RUN_TEST_BARE")
READ d$
IF c$ = "" THEN
    x = 123
    ENVIRON "QBX_RUN_TEST_BARE=1"
    _ECHO "PASS1: d="; d$; " x="; x
    RUN
ELSE
    _ECHO "PASS2: d="; d$; " x="; x
    ENVIRON "QBX_RUN_TEST_BARE="
    SYSTEM
END IF

DATA "first", "second"

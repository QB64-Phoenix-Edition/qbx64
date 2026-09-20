$CONSOLE:ONLY

$IF WIN THEN

    ' Windows can't use regular DECLARE LIBRARY to link against a dll, just skip this test
    _ECHO 5

$ELSE

    $IF _ARM_ THEN
        DECLARE LIBRARY "./lib-arm"
            FUNCTION add_values& (BYVAL v1 AS LONG, BYVAL v2 AS LONG)
        END DECLARE
    $ELSE
        DECLARE LIBRARY "./lib-x64"
            FUNCTION add_values& (BYVAL v1 AS LONG, BYVAL v2 AS LONG)
        END DECLARE
    $END IF

    result = add_values&(2, 3)
    _ECHO result

$END IF

SYSTEM

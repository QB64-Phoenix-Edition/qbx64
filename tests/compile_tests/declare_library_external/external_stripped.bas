$CONSOLE:ONLY

$IF LINUX THEN

' This file is missing the regular symbol table and only contains the dynamic symbol table
$IF _ARM_ THEN
    DECLARE LIBRARY "./libstripped-arm"
        FUNCTION add_values&(BYVAL v1 AS LONG, BYVAL v2 as LONG)
    END DECLARE
$ELSE
    DECLARE LIBRARY "./libstripped"
        FUNCTION add_values&(BYVAL v1 AS LONG, BYVAL v2 as LONG)
    END DECLARE
$END IF

result = add_values&(2, 3)
_ECHO result


$ELSE

' Windows can't use regular DECLARE LIBRARY to link against a dll, just skip this test
'
' Mac OS dylib files don't have a dynamic symbol table, so also nothing to test
_ECHO 5

$END IF

SYSTEM

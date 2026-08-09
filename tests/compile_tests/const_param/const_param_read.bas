$CONSOLE:ONLY

SUB PrintConst (CONST a%)
    PRINT a%
END SUB

FUNCTION GetConst% (CONST a%)
    GetConst% = a%
END FUNCTION

PrintConst 42
PRINT GetConst%(7)

SYSTEM

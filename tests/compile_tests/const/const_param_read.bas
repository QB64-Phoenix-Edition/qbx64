$CONSOLE:ONLY

SUB PrintConst (CONST a%)
    _ECHO a%
END SUB

FUNCTION GetConst% (CONST a%)
    GetConst% = a%
END FUNCTION

PrintConst 42
_ECHO GetConst%(7)

SYSTEM

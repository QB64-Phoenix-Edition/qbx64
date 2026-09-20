CONST BASE_OFFSET = 100
CONST STEP_VAL = 5

_ENUM Config
    First = BASE_OFFSET
    Second = Config.First + STEP_VAL
    Third
END _ENUM

CONST DERIVED_VAL = Config.Third * 2

_ECHO Config.First; Config.Second; Config.Third
_ECHO DERIVED_VAL
SYSTEM

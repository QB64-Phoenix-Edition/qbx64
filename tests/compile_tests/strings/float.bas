$CONSOLE:ONLY

num## = _PI(10): typ$ = "_FLOAT": mi% = 1: ma% = 19

_ECHO "Printing _PI(10) as "; typ$; ":"
_ECHO "  default:  "; _TOSTR$(num##)
FOR x% = 0 TO 20
    _ECHO USING "## digits:  "; x%;
    num$ = _TOSTR$(num##, x%)
    _ECHO num$; SPC(ma% + 5 - LEN(num$));
    IF x% < mi% THEN
        _ECHO "(forced to at least 1 digit)"
    ELSEIF x% > ma% THEN
        _ECHO "(cropped to max. digits for "; typ$; ")"
    ELSEIF x% > 1 _ANDALSO INSTR(num$, ".") > 0 _ANDALSO LEN(num$) < x% + 1 THEN
        _ECHO "(rounding eliminated digit(s))"
    ELSE
        _ECHO
    END IF
NEXT x%

SYSTEM


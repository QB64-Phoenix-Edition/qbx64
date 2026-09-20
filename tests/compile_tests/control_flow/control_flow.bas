DIM i%
i% = 0
WHILE i% < 3
    _ECHO "W"; i%;
    i% = i% + 1
WEND
_ECHO

DIM j%
j% = 0
DO WHILE j% < 2
    _ECHO "D"; j%;
    j% = j% + 1
LOOP
_ECHO

DIM k%
k% = 0
DO
    _ECHO "U"; k%;
    k% = k% + 1
LOOP UNTIL k% = 2
_ECHO

DIM a%
FOR a% = 1 TO 3
    IF a% = 1 THEN
        _ECHO "I1";
    ELSEIF a% = 2 THEN
        _ECHO "I2";
    ELSE
        _ECHO "I3";
    END IF
NEXT a%
_ECHO

DIM s%
FOR s% = 1 TO 4
    SELECT CASE s%
        CASE 1
            _ECHO "S1";
        CASE 2 TO 3
            _ECHO "S23";
        CASE IS >= 4
            _ECHO "S4";
        CASE ELSE
            _ECHO "SX";
    END SELECT
NEXT s%
SYSTEM

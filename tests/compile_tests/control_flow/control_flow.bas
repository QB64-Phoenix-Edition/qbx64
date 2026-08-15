DIM i%
i% = 0
WHILE i% < 3
    PRINT "W"; i%;
    i% = i% + 1
WEND
PRINT

DIM j%
j% = 0
DO WHILE j% < 2
    PRINT "D"; j%;
    j% = j% + 1
LOOP
PRINT

DIM k%
k% = 0
DO
    PRINT "U"; k%;
    k% = k% + 1
LOOP UNTIL k% = 2
PRINT

DIM a%
FOR a% = 1 TO 3
    IF a% = 1 THEN
        PRINT "I1";
    ELSEIF a% = 2 THEN
        PRINT "I2";
    ELSE
        PRINT "I3";
    END IF
NEXT a%
PRINT

DIM s%
FOR s% = 1 TO 4
    SELECT CASE s%
        CASE 1
            PRINT "S1";
        CASE 2 TO 3
            PRINT "S23";
        CASE IS >= 4
            PRINT "S4";
        CASE ELSE
            PRINT "SX";
    END SELECT
NEXT s%
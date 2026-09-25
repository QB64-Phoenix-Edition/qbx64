$CONSOLE:ONLY
DIM a AS INTEGER
a = 123
DIM s AS STRING
s = VARPTR$(a)

' Check format: starts with \x01VAR:I:
IF LEFT$(s, 7) = CHR$(1) + "VAR:I:" AND RIGHT$(s, 1) = ";" AND LEN(s) = 24 THEN
    _ECHO "VARPTR$ FORMAT PASS"
ELSE
    _ECHO "VARPTR$ FORMAT FAIL: len="; LEN(s); " str="; s
END IF

DIM strVar AS STRING
strVar = "Hello"
DIM s2 AS STRING
s2 = VARPTR$(strVar)

IF LEFT$(s2, 7) = CHR$(1) + "VAR:T:" AND RIGHT$(s2, 1) = ";" AND LEN(s2) = 24 THEN
    _ECHO "VARPTR$ STRING PASS"
ELSE
    _ECHO "VARPTR$ STRING FAIL: len="; LEN(s2)
END IF

SYSTEM

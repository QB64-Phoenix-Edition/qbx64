$CONSOLE:ONLY
OPTION _EXPLICIT

DIM SHARED values(1 TO 3) AS INTEGER
DIM SHARED dynamicValues() AS INTEGER
DIM SHARED countValue AS INTEGER
DIM SHARED codeText AS STRING * 3
DIM SHARED tags(2 TO 4) AS STRING * 3
DIM codeText$4
REDIM dynamicValues(5 TO 7) AS INTEGER

FillStorage
SetElement values%(), 2, 5
SetElement dynamicValues%(), 6, 8
codeText$4 = "WXYZQ"

_ECHO LTRIM$(STR$(values(2))) + "," + LTRIM$(STR$(countValue)) + "," + LTRIM$(STR$(dynamicValues(6)))
_ECHO LTRIM$(STR$(LBOUND(values%))) + "," + LTRIM$(STR$(UBOUND(dynamicValues%)))
_ECHO "[" + codeText + "][" + codeText$3 + "][" + codeText$4 + "][" + tags(3) + "]"

ERASE values%
ERASE tags$
_ECHO LTRIM$(STR$(values(2))) + "," + LTRIM$(STR$(ASC(tags(3)))) + "," + LTRIM$(STR$(LEN(tags(3))))
SYSTEM

SUB FillStorage
    values%(2) = 4
    countValue% = values%(2)
    codeText$ = "ABCDE"
    tags$(3) = "F"
END SUB

SUB SetElement (items() AS INTEGER, BYVAL indexValue AS INTEGER, BYVAL newValue AS INTEGER)
    items%(indexValue) = newValue
END SUB

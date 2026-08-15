$CONSOLE:ONLY

DIM SHARED counter AS INTEGER

FUNCTION AddOne (BYVAL n AS INTEGER) AS INTEGER
    counter = counter + 1
    AddOne = n + 1
END FUNCTION

DEF FNAddTwo (BYVAL n AS INTEGER) AS INTEGER
    counter = counter + 1
    FNAddTwo = n + 2
END DEF

counter = 0
CALL AddOne(5)
CALL FNAddTwo(5)
PRINT counter
SYSTEM

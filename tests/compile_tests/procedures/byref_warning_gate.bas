$CONSOLE:ONLY

SUB AddOne (n AS INTEGER)
    n = n + 1
END SUB

DIM x AS INTEGER
x = 10
AddOne 5
AddOne x + 2
_ECHO STR$(x)

SYSTEM

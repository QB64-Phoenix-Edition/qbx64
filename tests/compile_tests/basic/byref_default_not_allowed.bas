SUB Touch (BYREF x AS INTEGER = 1)
    x = x + 1
END SUB

DIM n AS INTEGER
n = 0
CALL Touch(n)
SYSTEM

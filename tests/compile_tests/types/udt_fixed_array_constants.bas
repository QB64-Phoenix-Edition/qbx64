CONST MAX_ITEMS = 5
CONST MIN_ITEMS = 1

TYPE Student
    grades(MIN_ITEMS TO MAX_ITEMS - 1) AS INTEGER
    flags(MAX_ITEMS * 2) AS SINGLE
END TYPE

DIM s AS Student
s.grades(1) = 100
s.grades(4) = 90
s.flags(0) = 1.0
s.flags(10) = 0.0

PRINT s.grades(1)
PRINT s.grades(4)
PRINT s.flags(0)
PRINT s.flags(10)

SYSTEM

$CONSOLE:ONLY

_ENUM Colors
    Black
    Blue
    Green
    Cyan
    Red = 10
    Magenta
    Yellow
    White
END _ENUM

DIM c AS Colors
c = Colors.Red
PRINT c

c = Colors.Black
PRINT c

c = Colors.White
PRINT c

c = c + 5
PRINT c

IF c = 18 THEN PRINT "Math works"

SELECT CASE Colors.Magenta
    CASE Colors.Red
        PRINT "Red"
    CASE Colors.Magenta
        PRINT "Magenta"
    CASE Colors.Yellow
        PRINT "Yellow"
    CASE ELSE
        PRINT "Other"
END SELECT

DIM counts(Colors.Black TO Colors.Cyan) AS LONG
counts(Colors.Green) = 42
PRINT counts(Colors.Green)

SUB PrintColor (c AS Colors)
    PRINT "Color is"; c
END SUB

PrintColor Colors.Blue

SYSTEM

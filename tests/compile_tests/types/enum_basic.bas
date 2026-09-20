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
_ECHO c

c = Colors.Black
_ECHO c

c = Colors.White
_ECHO c

c = c + 5
_ECHO c

IF c = 18 THEN _ECHO "Math works"

SELECT CASE Colors.Magenta
    CASE Colors.Red
        _ECHO "Red"
    CASE Colors.Magenta
        _ECHO "Magenta"
    CASE Colors.Yellow
        _ECHO "Yellow"
    CASE ELSE
        _ECHO "Other"
END SELECT

DIM counts(Colors.Black TO Colors.Cyan) AS LONG
counts(Colors.Green) = 42
_ECHO counts(Colors.Green)

SUB PrintColor (c AS Colors)
    _ECHO "Color is"; c
END SUB

PrintColor Colors.Blue

SYSTEM

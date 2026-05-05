$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify function return value/copy semantics for strings

FUNCTION Greet (nm AS STRING) AS STRING
    Greet = "Hello, " + nm
END FUNCTION

FUNCTION Repeat (s AS STRING, n AS LONG) AS STRING
    DIM result AS STRING
    DIM i AS LONG
    result = ""
    FOR i = 1 TO n
        result = result + s
    NEXT i
    Repeat = result
END FUNCTION

DIM r AS STRING
r = Greet("World")
PRINT r

' Ensure returned value is independent of original (copy semantics)
DIM original AS STRING
original = "X"
r = Greet(original)
original = "Y"
PRINT r

PRINT Repeat("ab", 3)

SYSTEM

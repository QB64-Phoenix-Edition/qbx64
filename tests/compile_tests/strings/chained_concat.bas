$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify chained string concatenation produces correct result and
' does not corrupt intermediate temporaries

DIM a AS STRING
DIM b AS STRING
DIM c AS STRING

a = "foo"
b = "bar"
c = "baz"

PRINT a + b + c
PRINT "x" + "y" + "z"
PRINT a + "-" + b + "-" + c
PRINT LEFT$(a + b + c, 4)

SYSTEM

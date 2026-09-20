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

_ECHO a + b + c
_ECHO "x" + "y" + "z"
_ECHO a + "-" + b + "-" + c
_ECHO LEFT$(a + b + c, 4)

SYSTEM

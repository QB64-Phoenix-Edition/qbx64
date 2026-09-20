$CONSOLE:ONLY

DEF FNAdd% (a%, b%) = a% + b%

DIM x%, y%, z%
x% = 10
y% = 20
z% = FNAdd%(x%, y%)
_ECHO z%

SYSTEM

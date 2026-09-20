$CONSOLE:ONLY
OPTION _EXPLICIT

REDIM a(55, 66, 12) AS STRING
a(33, 33, 10) = "six"
a(11, 11, 11) = "seven"
REDIM _RETAIN a(11 TO 1024, 5 TO 66, -3 TO 12) AS STRING
a(11, 66, -3) = "nothing"
_ECHO a(33, 33, 10)
_ECHO a(11, 11, 11)
system

$CONSOLE:ONLY
OPTION _EXPLICIT

DIM values() AS LONG
REDIM values(1 TO 3) AS LONG
values(1) = 10
values(2) = 20
values(3) = 30
_ECHO values(1); values(2); values(3)
SYSTEM

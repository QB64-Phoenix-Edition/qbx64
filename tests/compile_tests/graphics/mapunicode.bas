$CONSOLE:ONLY
_ECHO "Char 65 ('A') unicode:"; _MAPUNICODE(65)
_ECHO "Char 1 (Smiley) unicode:"; _MAPUNICODE(1)
_MAPUNICODE 1040 TO 128
_ECHO "Char 128 remapped unicode:"; _MAPUNICODE(128)
_MAPUNICODE 1041, 129
_ECHO "Char 129 remapped unicode:"; _MAPUNICODE(129)
_ECHO "MapUnicode OK"
SYSTEM

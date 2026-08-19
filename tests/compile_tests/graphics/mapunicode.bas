$CONSOLE:ONLY
PRINT "Char 65 ('A') unicode:"; _MAPUNICODE(65)
PRINT "Char 1 (Smiley) unicode:"; _MAPUNICODE(1)
_MAPUNICODE 1040 TO 128
PRINT "Char 128 remapped unicode:"; _MAPUNICODE(128)
_MAPUNICODE 1041, 129
PRINT "Char 129 remapped unicode:"; _MAPUNICODE(129)
PRINT "MapUnicode OK"

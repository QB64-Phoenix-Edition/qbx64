$CONSOLE:ONLY
ON ERROR GOTO errorhand

CHDIR _STARTDIR$

_MIDISOUNDBANK "./test-soundfont.sf2"

handle = _SNDOPEN("./midi.mid")
IF handle > 0 THEN
    PRINT "Sound handle valid"
ELSE
    PRINT "Sound handle invalid"
END IF

SYSTEM

errorhand:
PRINT "Error:"; ERR; ", Line:"; _ERRORLINE
RESUME NEXT

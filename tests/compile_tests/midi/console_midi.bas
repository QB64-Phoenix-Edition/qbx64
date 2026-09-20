$CONSOLE:ONLY
ON ERROR GOTO errorhand

CHDIR _STARTDIR$

_MIDISOUNDBANK "./test-soundfont.sf2"

handle = _SNDOPEN("./midi.mid")
IF handle > 0 THEN
    _ECHO "Sound handle valid"
ELSE
    _ECHO "Sound handle invalid"
END IF

SYSTEM

errorhand:
_ECHO "Error:"; ERR; ", Line:"; _ERRORLINE
RESUME NEXT

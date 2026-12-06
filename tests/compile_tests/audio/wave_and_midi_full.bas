$CONSOLE:ONLY
OPTION _EXPLICIT

' 1. _WAVE with _BYTE array (whole & indexed slice) + SINGLE array
DIM byteWave(0 TO 255) AS _BYTE
DIM i AS LONG
FOR i = 0 TO 255
    byteWave(i) = INT(127 * SIN(2 * 3.14159265# * i / 256))
NEXT i
_WAVE 0, byteWave()
_WAVE 1, byteWave(64), 128

DIM singleWave(0 TO 63) AS SINGLE
FOR i = 0 TO 63
    singleWave(i) = SIN(2 * 3.14159265# * i / 64)
NEXT i
_WAVE 2, singleWave()

' Trigger brief background PSG note on voice 0 with custom waveform 10
PLAY "MB"
SOUND 440, 0.05, 0.5, 0, 10, , 0
_ECHO "WAVE_OK"

' 2. Default internal GM SoundFont MIDI load + playback controls
DIM m AS LONG
m = _SNDOPEN("../midi/midi.mid")
_ECHO "DEFAULT_MIDI_VALID:"; (m > 0)
_ECHO "MIDI_LEN_POS:"; (_SNDLEN(m) > 0#)

_SNDPLAY m
_ECHO "MIDI_PLAYING:"; _SNDPLAYING(m)
_SNDPAUSE m
_ECHO "MIDI_PAUSED:"; _SNDPAUSED(m)
_SNDSETPOS m, 0.5#
_ECHO "MIDI_POS_OK:"; (_SNDGETPOS(m) >= 0.49#)
_SNDBAL m, -0.5!, 10!, 0!

DIM mb AS _MEM
mb = _MEMSOUND(m)
_ECHO "MEMSOUND_MIDI:"; (mb.SIZE > 0); "TYPE:"; mb.TYPE
IF mb.SOUND = m THEN _MEMFREE mb

_SNDSTOP m
_ECHO "MIDI_STOPPED:"; (_SNDPLAYING(m) = 0)
_SNDCLOSE m

' 3. Missing soundbank disables subsequent MIDI _SNDOPEN cleanly, empty string restores internal bank
_MIDISOUNDBANK "nonexistent_soundfont_missing.sf2"
DIM failH AS LONG
failH = _SNDOPEN("../midi/midi.mid")
_ECHO "BAD_BANK_FAIL:"; (failH = 0)

_MIDISOUNDBANK ""
DIM okH AS LONG
okH = _SNDOPEN("../midi/midi.mid")
_ECHO "RESET_BANK_OK:"; (okH > 0)
IF okH > 0 THEN _SNDCLOSE okH

SYSTEM

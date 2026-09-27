$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify mixed dynamic (STRING) and fixed-length (STRING * N) conversions and comparisons

DIM dyn AS STRING
DIM fxd AS STRING * 5

' Assignment: fixed <- dynamic (truncate/pad)
dyn = "Hi"
fxd = dyn
_ECHO fxd            ' "Hi   " - padded to 5 chars
_ECHO LEN(fxd)       '  5

' Assignment: dynamic <- fixed (full N chars including trailing spaces)
dyn = fxd
_ECHO LEN(dyn)       '  5

' Comparison: fixed equals padded dynamic
dyn = "Hi   "
_ECHO (fxd = dyn)    ' -1 (true)

' Fixed longer than N is truncated on assignment
fxd = "ABCDEFGH"
_ECHO fxd            ' "ABCDE"

' Dynamic from fixed via explicit LEN-trim
dyn = RTRIM$(fxd)
_ECHO dyn            ' "ABCDE" (no trailing spaces to trim here)

SYSTEM

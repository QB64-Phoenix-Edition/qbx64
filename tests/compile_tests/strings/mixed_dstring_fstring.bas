$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify mixed dynamic (STRING) and fixed-length (STRING * N) conversions and comparisons

DIM dyn AS STRING
DIM fix AS STRING * 5

' Assignment: fixed <- dynamic (truncate/pad)
dyn = "Hi"
fix = dyn
_ECHO fix            ' "Hi   " - padded to 5 chars
_ECHO LEN(fix)       '  5

' Assignment: dynamic <- fixed (full N chars including trailing spaces)
dyn = fix
_ECHO LEN(dyn)       '  5

' Comparison: fixed equals padded dynamic
dyn = "Hi   "
_ECHO (fix = dyn)    ' -1 (true)

' Fixed longer than N is truncated on assignment
fix = "ABCDEFGH"
_ECHO fix            ' "ABCDE"

' Dynamic from fixed via explicit LEN-trim
dyn = RTRIM$(fix)
_ECHO dyn            ' "ABCDE" (no trailing spaces to trim here)

SYSTEM

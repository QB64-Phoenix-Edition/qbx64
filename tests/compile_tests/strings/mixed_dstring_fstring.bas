$CONSOLE:ONLY
OPTION _EXPLICIT

' Verify mixed dynamic (STRING) and fixed-length (STRING * N) conversions and comparisons

DIM dyn AS STRING
DIM fix AS STRING * 5

' Assignment: fixed <- dynamic (truncate/pad)
dyn = "Hi"
fix = dyn
PRINT fix            ' "Hi   " - padded to 5 chars
PRINT LEN(fix)       '  5

' Assignment: dynamic <- fixed (full N chars including trailing spaces)
dyn = fix
PRINT LEN(dyn)       '  5

' Comparison: fixed equals padded dynamic
dyn = "Hi   "
PRINT (fix = dyn)    ' -1 (true)

' Fixed longer than N is truncated on assignment
fix = "ABCDEFGH"
PRINT fix            ' "ABCDE"

' Dynamic from fixed via explicit LEN-trim
dyn = RTRIM$(fix)
PRINT dyn            ' "ABCDE" (no trailing spaces to trim here)

SYSTEM

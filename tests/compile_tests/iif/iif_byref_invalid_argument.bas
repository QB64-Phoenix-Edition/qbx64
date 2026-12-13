$CONSOLE:ONLY

TakeInteger _IIF(-1, "left", "right")
CALL TakeInteger(LEFT$("abc", 1))
_ECHO TextLength%(_IIF(-1, 2, 3))
_IIF(-1, a%, b%) = 7
SYSTEM

SUB TakeInteger (n AS INTEGER)
    n = n + 1
END SUB

FUNCTION TextLength% (s AS STRING)
    TextLength% = LEN(s)
END FUNCTION

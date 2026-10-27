$CONSOLE:ONLY

DEF FNHello$ (userName$)
    FNHello$ = "Hello, " + userName$
END DEF

_ECHO FNHello$("World")

SYSTEM

$CONSOLE:ONLY

DEF FNHello$ (name$)
    FNHello$ = "Hello, " + name$
END DEF

_ECHO FNHello$("World")

SYSTEM

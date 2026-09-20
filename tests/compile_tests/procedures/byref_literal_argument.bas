FUNCTION Inc% (BYREF x AS INTEGER)
    x = x + 1
    Inc% = x
END FUNCTION

_ECHO Inc%(1)
SYSTEM

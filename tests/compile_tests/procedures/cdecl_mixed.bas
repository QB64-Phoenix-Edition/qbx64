$CONSOLE:ONLY

' Test mixing CDECL (C linkage) and non-CDECL (C++ linkage) in a single DECLARE STATIC LIBRARY block
DECLARE STATIC LIBRARY "./mix"
    FUNCTION mix_c& CDECL (BYVAL x AS LONG)
    FUNCTION mix_cpp& (BYVAL x AS LONG)
END DECLARE

_ECHO STR$(mix_c&(5))
_ECHO STR$(mix_cpp&(5))

SYSTEM

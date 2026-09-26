$CONSOLE:ONLY

' Standalone external C++ procedure declaration without CDECL
DECLARE FUNCTION MultiplyCpp& ALIAS "standalone_cpp_mult" (BYVAL a AS LONG, BYVAL b AS LONG)

DIM result AS LONG
result = MultiplyCpp&(6, 7)
_ECHO STR$(result)

SYSTEM

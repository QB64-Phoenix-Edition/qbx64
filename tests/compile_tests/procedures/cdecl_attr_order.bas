$CONSOLE:ONLY

' Test both ALIAS before CDECL and CDECL before ALIAS
DECLARE FUNCTION c_mult& ALIAS "c_mult_impl" CDECL (BYVAL a AS LONG, BYVAL b AS LONG)
DECLARE SUB c_inc CDECL ALIAS "c_inc_impl" (n AS LONG)

_ECHO STR$(c_mult&(8, 9))

DIM v AS LONG
v = 10
c_inc v
_ECHO STR$(v)

SYSTEM

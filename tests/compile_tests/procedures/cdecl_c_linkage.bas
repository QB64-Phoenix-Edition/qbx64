$CONSOLE:ONLY

' Standalone QuickBASIC 4.5 CDECL declarations
DECLARE FUNCTION c_add& CDECL (BYVAL a AS LONG, BYVAL b AS LONG)
DECLARE SUB c_double CDECL (n AS LONG)

' Inside DECLARE LIBRARY block with CDECL
DECLARE LIBRARY ""
    FUNCTION c_sub& CDECL (BYVAL a AS LONG, BYVAL b AS LONG)
END DECLARE

DIM sum AS LONG
sum = c_add&(10, 20)
_ECHO STR$(sum)

DIM val AS LONG
val = 7
c_double val
_ECHO STR$(val)

DIM diff AS LONG
diff = c_sub&(100, 42)
_ECHO STR$(diff)

SYSTEM

$CONSOLE:ONLY

DECLARE LIBRARY
    FUNCTION StrLen& ALIAS "strlen" LIBRARY "" (BYVAL s AS STRING)
    FUNCTION StrCmp& ALIAS "strcmp" LIBRARY "" (s1 AS STRING, BYVAL s2 AS STRING)
END DECLARE

l = StrLen&("hello")
PRINT l

c = StrCmp&("abc", "abc")
PRINT c

c = StrCmp&("abc", "aaa")
PRINT c

c = StrCmp&("aaa", "abc")
PRINT c

SYSTEM

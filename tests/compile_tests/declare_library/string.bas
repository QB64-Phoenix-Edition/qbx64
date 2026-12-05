$CONSOLE:ONLY

DECLARE LIBRARY
    FUNCTION StrLen& ALIAS "strlen" LIBRARY "" (BYVAL s AS STRING)
    FUNCTION StrCmp& ALIAS "strcmp" LIBRARY "" (s1 AS STRING, BYVAL s2 AS STRING)
END DECLARE

l = StrLen&("hello")
_ECHO l

c = StrCmp&("abc", "abc")
_ECHO SGN(c)

c = StrCmp&("abc", "aaa")
_ECHO SGN(c)

c = StrCmp&("aaa", "abc")
_ECHO SGN(c)

SYSTEM

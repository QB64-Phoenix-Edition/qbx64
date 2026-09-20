$CONSOLE:ONLY

h& = _OPENCLIENT("https://example.com")

length&& = LOF(h&)

result$ = ""
WHILE NOT EOF(h&)
    _LIMIT 20
    GET #h&, , s$
    result$ = result$ + s$
WEND


' Strip off the trailing slash if it's there to make the result consistent
url$ = _CONNECTIONADDRESS$(h&)
IF MID$(url$, LEN(url$), 1) = "/" THEN
    url$ = LEFT$(url$, LEN(url$) - 1)
END IF

_ECHO "Content-Length: "; _IIF(length&& >= 0, length&&, LEN(result$))
_ECHO "Url: "; url$
_ECHO "Status Code: "; _STATUSCODE(h&)
_ECHO
_ECHO result$

CLOSE h&

SYSTEM

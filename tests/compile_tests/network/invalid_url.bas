$Console:Only
ON ERROR GOTO errorhand

' This domain isn't valid at all, an error is triggered
h& = _OpenClient("HTTP:NotARealURL")
_ECHO h&

' Only HTTP URLs are supported, an error is triggered
h& = _OpenClient("HTTP:ftp://example.com")
_ECHO h&

System

errorhand:
_ECHO "Error:"; ERR; ", Line:"; _ERRORLINE
RESUME NEXT

$Console:Only
ON ERROR GOTO errorhand

h& = _OpenHost("TCP/IP:50000")

' Error, invalid handle type
_ECHO _StatusCode(h&)

' Errors, invalid handle numbers
_ECHO _StatusCode(0)
_ECHO _StatusCode(20)

System

errorhand:
_ECHO "Error:"; ERR; ", Line:"; _ERRORLINE
RESUME NEXT

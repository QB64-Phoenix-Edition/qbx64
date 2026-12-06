$CONSOLE:ONLY
OPTION _EXPLICIT

FUNCTION ExtractPort$ (addr AS STRING)
    DIM p1 AS LONG, p2 AS LONG
    p1 = INSTR(addr, ":")
    IF p1 = 0 THEN EXIT FUNCTION
    p2 = INSTR(p1 + 1, addr, ":")
    IF p2 = 0 THEN
        ExtractPort$ = MID$(addr, p1 + 1)
    ELSE
        ExtractPort$ = MID$(addr, p1 + 1, p2 - p1 - 1)
    END IF
END FUNCTION

' 1. Dual-stack TCP host accepting IPv4 (127.0.0.1) & IPv6 ([::1]) clients
DIM h AS LONG
h = _OPENHOST("TCP/IP:0")
_ECHO "TCP_HOST:"; (h < 0)
DIM tcpPort AS STRING
tcpPort = ExtractPort$(_CONNECTIONADDRESS$(h))

DIM c4 AS LONG, c6 AS LONG
c4 = _OPENCLIENT("TCP/IP:" + tcpPort + ":127.0.0.1")
c6 = _OPENCLIENT("TCP/IP:" + tcpPort + ":[::1]")
_ECHO "TCP_CLIENTS:"; (c4 < 0 AND c6 < 0)

DIM a4 AS LONG, a6 AS LONG
DIM iter AS LONG
FOR iter = 1 TO 50
    IF a4 = 0 THEN a4 = _OPENCONNECTION(h)
    IF a6 = 0 THEN a6 = _OPENCONNECTION(h)
    IF a4 < 0 AND a6 < 0 THEN EXIT FOR
    _DELAY 0.01
NEXT iter
_ECHO "TCP_ACCEPTED:"; (a4 < 0 AND a6 < 0)

DIM msg4 AS STRING, msg6 AS STRING
msg4 = "HELLO4"
msg6 = "HELLO6"
PUT #c4, , msg4
PUT #c6, , msg6

DIM r4 AS STRING, r6 AS STRING, chunk AS STRING
FOR iter = 1 TO 50
    GET #a4, , chunk
    r4 = r4 + chunk
    GET #a6, , chunk
    r6 = r6 + chunk
    IF LEN(r4) >= 6 AND LEN(r6) >= 6 THEN EXIT FOR
    _DELAY 0.01
NEXT iter
_ECHO "TCP_RX:"; r4; "/"; r6

CLOSE c4
CLOSE c6
CLOSE a4
CLOSE a6
CLOSE h

' 2. Dual-stack UDP host & client round-trip
DIM uh AS LONG
uh = _OPENHOST("UDP:0")
_ECHO "UDP_HOST:"; (uh < 0)
DIM udpPort AS STRING
udpPort = ExtractPort$(_CONNECTIONADDRESS$(uh))

DIM uc AS LONG
uc = _OPENCLIENT("UDP:" + udpPort + ":127.0.0.1")
_ECHO "UDP_CLIENT:"; (uc < 0 AND _CONNECTED(uc) = -1)

DIM ping AS STRING, pong AS STRING, ur AS STRING, cr AS STRING
ping = "PING"
PUT #uc, , ping
FOR iter = 1 TO 50
    GET #uh, , chunk
    ur = ur + chunk
    IF LEN(ur) >= 4 THEN EXIT FOR
    _DELAY 0.01
NEXT iter

pong = "PONG"
PUT #uh, , pong
FOR iter = 1 TO 50
    GET #uc, , chunk
    cr = cr + chunk
    IF LEN(cr) >= 4 THEN EXIT FOR
    _DELAY 0.01
NEXT iter
_ECHO "UDP_RX:"; ur; "/"; cr

CLOSE uc
CLOSE uh

SYSTEM

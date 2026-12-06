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

IF COMMAND$(1) = "--http-server" THEN
    DIM portFile AS STRING: portFile = COMMAND$(2)
    DIM srv AS LONG: srv = _OPENHOST("TCP/IP:0")
    IF srv >= 0 THEN SYSTEM 1
    DIM portStr AS STRING: portStr = ExtractPort$(_CONNECTIONADDRESS$(srv))
    DIM fh AS LONG: fh = FREEFILE
    OPEN portFile + ".tmp" FOR OUTPUT AS #fh
    PRINT #fh, portStr
    CLOSE #fh
    NAME portFile + ".tmp" AS portFile

    DIM startT AS DOUBLE: startT = TIMER
    DIM cli AS LONG: cli = 0
    DO WHILE cli = 0 AND (TIMER - startT) < 5
        cli = _OPENCONNECTION(srv)
        _LIMIT 100
    LOOP
    IF cli < 0 THEN
        DIM req AS STRING
        DIM waitT AS DOUBLE: waitT = TIMER
        DO WHILE INSTR(req, CHR$(13) + CHR$(10) + CHR$(13) + CHR$(10)) = 0 AND (TIMER - waitT) < 2
            DIM chunk AS STRING
            GET #cli, , chunk
            req = req + chunk
            _LIMIT 100
        LOOP
        DIM body AS STRING: body = "Hello HTTP!"
        DIM resp AS STRING
        resp = "HTTP/1.0 200 OK" + CHR$(13) + CHR$(10)
        resp = resp + "Content-Type: text/plain" + CHR$(13) + CHR$(10)
        resp = resp + "Content-Length: 11" + CHR$(13) + CHR$(10)
        resp = resp + "Connection: close" + CHR$(13) + CHR$(10) + CHR$(13) + CHR$(10) + body
        PUT #cli, , resp
        _DELAY 0.1
        CLOSE #cli
    END IF
    CLOSE #srv
    SYSTEM
END IF

DIM portFileName AS STRING: portFileName = "read_example_port.txt"
IF _FILEEXISTS(portFileName) THEN KILL portFileName
SHELL _DONTWAIT CHR$(34) + COMMAND$(0) + CHR$(34) + " --http-server " + portFileName

DIM tries AS LONG
DO WHILE NOT _FILEEXISTS(portFileName) AND tries < 60
    _DELAY 0.05
    tries = tries + 1
LOOP
IF NOT _FILEEXISTS(portFileName) THEN
    _ECHO "FAIL port file"
    SYSTEM 1
END IF

DIM pf AS LONG: pf = FREEFILE
DIM serverPort AS STRING
OPEN portFileName FOR INPUT AS #pf
LINE INPUT #pf, serverPort
CLOSE #pf
KILL portFileName
serverPort = _TRIM$(serverPort)

DIM targetUrl AS STRING: targetUrl = "http://127.0.0.1:" + serverPort
DIM h AS LONG: h = _OPENCLIENT(targetUrl)
IF h = 0 THEN
    _ECHO "FAIL connect "; targetUrl
    SYSTEM 1
END IF

DIM length AS _INTEGER64: length = LOF(h)
DIM result AS STRING: result = ""
DO WHILE NOT EOF(h)
    _LIMIT 50
    DIM s AS STRING
    GET #h, , s
    result = result + s
LOOP

DIM url AS STRING: url = _CONNECTIONADDRESS$(h)
IF RIGHT$(url, 1) = "/" THEN url = LEFT$(url, LEN(url) - 1)

_ECHO "Content-Length:"; _IIF(length >= 0, length, LEN(result))
_ECHO "Url matches:"; (url = "HTTP:" + targetUrl)
_ECHO "Status Code:"; _STATUSCODE(h)
_ECHO
_ECHO result

CLOSE h
SYSTEM

$CONSOLE:ONLY

' 1. _UPTIME test
DIM u AS DOUBLE, u2 AS DOUBLE
u = _UPTIME
_DELAY 0.05
u2 = _UPTIME
IF u >= 0 AND u2 > u THEN
    PRINT "Uptime OK"
ELSE
    PRINT "Uptime FAIL: "; u; u2
END IF

' 2. _DESKTOPREFRESHRATE test
DIM drr AS LONG
drr = _DESKTOPREFRESHRATE
IF drr > 0 THEN
    PRINT "DesktopRefreshRate OK"
ELSE
    PRINT "DesktopRefreshRate FAIL: "; drr
END IF

' 3. _MOUSEDISABLED and _MOUSEHIDE _DISABLE test
DIM md AS _BYTE
md = _MOUSEDISABLED
IF md = 0 THEN
    PRINT "MouseDisabled Initial OK"
ELSE
    PRINT "MouseDisabled Initial FAIL: "; md
END IF

_MOUSEHIDE _DISABLE
md = _MOUSEDISABLED
IF md = -1 THEN
    PRINT "MouseDisabled HideDisable OK"
ELSE
    PRINT "MouseDisabled HideDisable FAIL: "; md
END IF

_MOUSESHOW
md = _MOUSEDISABLED
IF md = 0 THEN
    PRINT "MouseDisabled Show OK"
ELSE
    PRINT "MouseDisabled Show FAIL: "; md
END IF

' 4. _MOUSEWHEEL (return type DOUBLE and optional axis argument)
DIM mw AS DOUBLE, mw0 AS DOUBLE, mw1 AS DOUBLE
mw = _MOUSEWHEEL
mw0 = _MOUSEWHEEL(0)
mw1 = _MOUSEWHEEL(1)
PRINT "MouseWheel OK"

' 5. _MOUSEMOVEMENTX and _MOUSEMOVEMENTY (return type DOUBLE)
DIM mmx AS DOUBLE, mmy AS DOUBLE
mmx = _MOUSEMOVEMENTX
mmy = _MOUSEMOVEMENTY
PRINT "MouseMovement OK"

' 6. _MOUSEMOVE with DOUBLE coordinates
_MOUSEMOVE 123.456, 789.012
PRINT "MouseMove OK"

' 7. _WINDOWHANDLE (return type _OFFSET and optional handleType argument)
DIM wh0 AS _OFFSET, wh1 AS _OFFSET, wh2 AS _OFFSET, wh3 AS _OFFSET
wh0 = _WINDOWHANDLE
wh1 = _WINDOWHANDLE(1)
wh2 = _WINDOWHANDLE(2)
wh3 = _WINDOWHANDLE(3)
PRINT "WindowHandle OK"

' 8. _WINDOWSIZELIMIT statement variants
_WINDOWSIZELIMIT (320, 200)-(800, 600)
_WINDOWSIZELIMIT (400, 300)
_WINDOWSIZELIMIT -(1024, 768)
_WINDOWSIZELIMIT
PRINT "WindowSizeLimit OK"

' 9. _MOUSECURSOR statement variants
DIM curImg AS LONG
curImg = _NEWIMAGE(16, 16, 32)
_MOUSECURSOR curImg, (8, 8)
_MOUSECURSOR curImg
_MOUSECURSOR 0
_FREEIMAGE curImg
PRINT "MouseCursor OK"

' 10. Lock keys functions
DIM cl AS LONG, nl AS LONG, sl AS LONG
cl = _CAPSLOCK
nl = _NUMLOCK
sl = _SCROLLLOCK
PRINT "Lock Keys OK"

' 11. _AXIS function (DOUBLE precision)
DIM ax AS DOUBLE
ax = _AXIS(1)
PRINT "Axis OK"

PRINT "All v4.7.0 Features OK"
SYSTEM

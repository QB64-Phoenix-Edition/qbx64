$CONSOLE:ONLY

' 1. _UPTIME test
DIM u AS DOUBLE, u2 AS DOUBLE
u = _UPTIME
_DELAY 0.05
u2 = _UPTIME
IF u >= 0 AND u2 > u THEN
    _ECHO "Uptime OK"
ELSE
    _ECHO "Uptime FAIL: "; u; u2
END IF

' 2. _DESKTOPREFRESHRATE test
DIM drr AS LONG
drr = _DESKTOPREFRESHRATE
IF drr > 0 THEN
    _ECHO "DesktopRefreshRate OK"
ELSE
    _ECHO "DesktopRefreshRate FAIL: "; drr
END IF

' 3. _MOUSEDISABLED and _MOUSEHIDE _DISABLE test
DIM md AS _BYTE
md = _MOUSEDISABLED
IF md = 0 THEN
    _ECHO "MouseDisabled Initial OK"
ELSE
    _ECHO "MouseDisabled Initial FAIL: "; md
END IF

_MOUSEHIDE _DISABLE
md = _MOUSEDISABLED
IF md = -1 THEN
    _ECHO "MouseDisabled HideDisable OK"
ELSE
    _ECHO "MouseDisabled HideDisable FAIL: "; md
END IF

_MOUSESHOW
md = _MOUSEDISABLED
IF md = 0 THEN
    _ECHO "MouseDisabled Show OK"
ELSE
    _ECHO "MouseDisabled Show FAIL: "; md
END IF

' 4. _MOUSEWHEEL (return type DOUBLE and optional axis argument)
DIM mw AS DOUBLE, mw0 AS DOUBLE, mw1 AS DOUBLE
mw = _MOUSEWHEEL
mw0 = _MOUSEWHEEL(0)
mw1 = _MOUSEWHEEL(1)
_ECHO "MouseWheel OK"

' 5. _MOUSEMOVEMENTX and _MOUSEMOVEMENTY (return type DOUBLE)
DIM mmx AS DOUBLE, mmy AS DOUBLE
mmx = _MOUSEMOVEMENTX
mmy = _MOUSEMOVEMENTY
_ECHO "MouseMovement OK"

' 6. _MOUSEMOVE with DOUBLE coordinates
_MOUSEMOVE 123.456, 789.012
_ECHO "MouseMove OK"

' 7. _WINDOWHANDLE (return type _OFFSET and optional handleType argument)
DIM wh0 AS _OFFSET, wh1 AS _OFFSET, wh2 AS _OFFSET, wh3 AS _OFFSET
wh0 = _WINDOWHANDLE
wh1 = _WINDOWHANDLE(1)
wh2 = _WINDOWHANDLE(2)
wh3 = _WINDOWHANDLE(3)
_ECHO "WindowHandle OK"

' 8. _WINDOWSIZELIMIT statement variants
_WINDOWSIZELIMIT (320, 200)-(800, 600)
_WINDOWSIZELIMIT (400, 300)
_WINDOWSIZELIMIT -(1024, 768)
_WINDOWSIZELIMIT
_ECHO "WindowSizeLimit OK"

' 9. _MOUSECURSOR statement variants
DIM curImg AS LONG
curImg = _NEWIMAGE(16, 16, 32)
_MOUSECURSOR curImg, (8, 8)
_MOUSECURSOR curImg
_MOUSECURSOR 0
_FREEIMAGE curImg
_ECHO "MouseCursor OK"

' 10. Lock keys functions
DIM cl AS LONG, nl AS LONG, sl AS LONG
cl = _CAPSLOCK
nl = _NUMLOCK
sl = _SCROLLLOCK
_ECHO "Lock Keys OK"

' 11. _AXIS function (DOUBLE precision)
DIM ax AS DOUBLE
ax = _AXIS(1)
_ECHO "Axis OK"

_ECHO "All v4.7.0 Features OK"
SYSTEM

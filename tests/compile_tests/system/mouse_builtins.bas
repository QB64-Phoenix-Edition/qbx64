$CONSOLE:ONLY
DIM mi AS LONG
DIM mx AS LONG, my AS LONG
DIM mmx AS SINGLE, mmy AS SINGLE
DIM mw AS LONG
DIM mb1 AS LONG, mb2 AS LONG, mb3 AS LONG
DIM mh AS LONG

mi = _MOUSEINPUT
mx = _MOUSEX
my = _MOUSEY
mmx = _MOUSEMOVEMENTX
mmy = _MOUSEMOVEMENTY
mw = _MOUSEWHEEL
mb1 = _MOUSEBUTTON(1)
mb2 = _MOUSEBUTTON(2)
mb3 = _MOUSEBUTTON(3)
mh = _MOUSEHIDDEN

_MOUSEHIDE
_MOUSESHOW
_MOUSEMOVE 10, 20

PRINT "MouseInput ="; mi
PRINT "MouseX ="; mx
PRINT "MouseY ="; my
PRINT "MouseMovementX ="; mmx
PRINT "MouseMovementY ="; mmy
PRINT "MouseWheel ="; mw
PRINT "MouseButton1 ="; mb1
PRINT "MouseButton2 ="; mb2
PRINT "MouseButton3 ="; mb3
PRINT "MouseHidden ="; mh
PRINT "Mouse Builtins OK"

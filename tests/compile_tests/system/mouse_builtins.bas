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

_ECHO "MouseInput ="; mi
_ECHO "MouseX ="; mx
_ECHO "MouseY ="; my
_ECHO "MouseMovementX ="; mmx
_ECHO "MouseMovementY ="; mmy
_ECHO "MouseWheel ="; mw
_ECHO "MouseButton1 ="; mb1
_ECHO "MouseButton2 ="; mb2
_ECHO "MouseButton3 ="; mb3
_ECHO "MouseHidden ="; mh
_ECHO "Mouse Builtins OK"
SYSTEM

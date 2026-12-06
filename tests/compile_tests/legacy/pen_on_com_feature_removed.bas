$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED lastErr AS LONG
ON ERROR GOTO err_handler

PEN ON
_ECHO "pen_stmt=" + LTRIM$(STR$(lastErr))
lastErr = 0

DIM pv AS LONG
pv = PEN(0)
_ECHO "pen_fn=" + LTRIM$(STR$(lastErr))
lastErr = 0

ON PEN(0) GOSUB dummy_label
_ECHO "on_pen=" + LTRIM$(STR$(lastErr))
lastErr = 0

ON COM(1) GOSUB dummy_label
_ECHO "on_com=" + LTRIM$(STR$(lastErr))
SYSTEM

err_handler:
lastErr = ERR
RESUME NEXT

dummy_label:
RETURN

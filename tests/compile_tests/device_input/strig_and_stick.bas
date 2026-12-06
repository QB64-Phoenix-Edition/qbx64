$CONSOLE:ONLY
OPTION _EXPLICIT

_ECHO "DEVICES:"; (_DEVICES >= 2)
_ECHO "DEV1:"; _DEVICE$(1)
_ECHO "DEV2:"; _DEVICE$(2)
_ECHO "WHEEL1:"; _WHEEL(1)
_ECHO "STICK:"; STICK(0); STICK(1); STICK(2); STICK(3)
_ECHO "STRIG:"; STRIG(0); STRIG(1); STRIG(4); STRIG(5)

' QB64-PE 2-argument forms and unbounded button/axis queries must work without Illegal Function Call
DIM s2 AS LONG: s2 = STICK(0, 2)
DIM s3 AS LONG: s3 = STICK(0, 3)
DIM st2 AS LONG: st2 = STRIG(0, 3)
DIM st8 AS LONG: st8 = STRIG(8)
_ECHO "EXT_RANGE_OK:"; (s2 >= 1 AND s2 <= 254); (s3 >= 1 AND s3 <= 254); (st2 = 0 OR st2 = -1); (st8 = 0 OR st8 = -1)

STRIG ON
STRIG(0) ON
ON STRIG(0) GOSUB StrigTrap
STRIG STOP
STRIG OFF

_ECHO "STRIG_STMT_OK"
SYSTEM

StrigTrap:
_ECHO "STRIG_FIRED"
RETURN

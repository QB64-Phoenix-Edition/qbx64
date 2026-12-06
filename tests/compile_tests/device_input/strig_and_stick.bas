$CONSOLE:ONLY
OPTION _EXPLICIT

_ECHO "DEVICES:"; (_DEVICES >= 2)
_ECHO "DEV1:"; _DEVICE$(1)
_ECHO "DEV2:"; _DEVICE$(2)
_ECHO "WHEEL1:"; _WHEEL(1)
DIM sx0 AS LONG: sx0 = STICK(0)
DIM sx1 AS LONG: sx1 = STICK(1)
DIM sx2 AS LONG: sx2 = STICK(2)
DIM sx3 AS LONG: sx3 = STICK(3)
_ECHO "STICK_OK:"; (sx0 >= 1 AND sx0 <= 254); (sx1 >= 1 AND sx1 <= 254); (sx2 >= 1 AND sx2 <= 254); (sx3 >= 1 AND sx3 <= 254)
DIM sb0 AS LONG: sb0 = STRIG(0)
DIM sb1 AS LONG: sb1 = STRIG(1)
DIM sb4 AS LONG: sb4 = STRIG(4)
DIM sb5 AS LONG: sb5 = STRIG(5)
_ECHO "STRIG_OK:"; (sb0 = 0 OR sb0 = -1); (sb1 = 0 OR sb1 = -1); (sb4 = 0 OR sb4 = -1); (sb5 = 0 OR sb5 = -1)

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

$CONSOLE:ONLY

$ALIGN:OFF

TYPE DefaultOff
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

$ALIGN:ON

TYPE DefaultOn
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

TYPE ExplicitPackedOn _PACKED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

$ALIGN:OFF

TYPE ExplicitAlignedOff _ALIGNED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

DIM o1 AS DefaultOff
DIM o2 AS DefaultOn
DIM o3 AS ExplicitPackedOn
DIM o4 AS ExplicitAlignedOff

PRINT "DO"; LEN(o1)
PRINT "DN"; LEN(o2)
PRINT "EP"; LEN(o3)
PRINT "EA"; LEN(o4)

SYSTEM

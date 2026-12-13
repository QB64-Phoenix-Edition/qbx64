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

_PACKED TYPE PrefixedPackedOn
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

_ALIGNED TYPE PrefixedAlignedOff
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

DIM o1 AS DefaultOff
DIM o2 AS DefaultOn
DIM o3 AS ExplicitPackedOn
DIM o4 AS ExplicitAlignedOff
DIM packed AS PrefixedPackedOn, aligned AS PrefixedAlignedOff, block AS _MEM

_ECHO "DO"; LEN(o1)
_ECHO "DN"; LEN(o2)
_ECHO "EP"; LEN(o3)
_ECHO "EA"; LEN(o4)

block = _MEM(packed)
_ECHO "Packed prefix:" + STR$(LEN(packed)) + "," + STR$(block.SIZE)
_MEMFREE block
block = _MEM(aligned)
_ECHO "Aligned prefix:" + STR$(LEN(aligned)) + "," + STR$(block.SIZE)
_MEMFREE block

SYSTEM

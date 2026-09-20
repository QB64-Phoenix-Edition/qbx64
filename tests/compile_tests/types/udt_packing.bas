$CONSOLE:ONLY

TYPE PackedType
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

TYPE AlignedType _ALIGNED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

TYPE ExplicitPackedType _PACKED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

DIM p AS PackedType
DIM a AS AlignedType
DIM e AS ExplicitPackedType
DIM mp AS _MEM
DIM ma AS _MEM
DIM me AS _MEM

mp = _MEM(p)
ma = _MEM(a)
me = _MEM(e)

_ECHO "P"; LEN(p); mp.SIZE
_ECHO "A"; LEN(a); ma.SIZE
_ECHO "E"; LEN(e); me.SIZE

SYSTEM

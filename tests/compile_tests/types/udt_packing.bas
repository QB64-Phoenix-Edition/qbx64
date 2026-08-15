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

PRINT "P"; LEN(p); mp.SIZE
PRINT "A"; LEN(a); ma.SIZE
PRINT "E"; LEN(e); me.SIZE

SYSTEM

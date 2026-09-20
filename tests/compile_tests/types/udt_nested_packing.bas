$CONSOLE:ONLY

TYPE Inner
    a AS _BYTE
    b AS LONG
END TYPE

TYPE AlignedInner _ALIGNED
    a AS _BYTE
    b AS LONG
END TYPE

TYPE PackedOuter
    i AS AlignedInner
    c AS _BYTE
END TYPE

TYPE AlignedOuter _ALIGNED
    i AS Inner
    c AS _BYTE
END TYPE

DIM po AS PackedOuter
DIM ao AS AlignedOuter
DIM mpo AS _MEM
DIM mao AS _MEM

mpo = _MEM(po)
mao = _MEM(ao)

_ECHO "PO"; LEN(po); mpo.SIZE
_ECHO "AO"; LEN(ao); mao.SIZE

SYSTEM

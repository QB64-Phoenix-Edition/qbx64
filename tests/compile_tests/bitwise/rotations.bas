$CONSOLE:ONLY
OPTION _EXPLICIT

DIM a AS _UNSIGNED _BYTE
DIM b AS _UNSIGNED INTEGER
DIM c AS _UNSIGNED LONG
DIM d AS _UNSIGNED _INTEGER64

a = &B11110000
b = &B1111111100000000
c = &B11111111111111110000000000000000
d = &B1111111111111111111111111111111100000000000000000000000000000000

_ECHO "*** Unsigned values ***"
_ECHO a; ":"; _BIN$(a)
_ECHO b; ":"; _BIN$(b)
_ECHO c; ":"; _BIN$(c)
_ECHO d; ":"; _BIN$(d)

_ECHO "Rotating left by 5"
_ECHO _ROL(a, 1); ":"; _BIN$(_ROL(a, 5))
_ECHO _ROL(b, 1); ":"; _BIN$(_ROL(b, 5))
_ECHO _ROL(c, 1); ":"; _BIN$(_ROL(c, 5))
_ECHO _ROL(d, 1); ":"; _BIN$(_ROL(d, 5))

_ECHO "Rotating right by 5"
_ECHO _ROR(a, 1); ":"; _BIN$(_ROR(a, 5))
_ECHO _ROR(b, 1); ":"; _BIN$(_ROR(b, 5))
_ECHO _ROR(c, 1); ":"; _BIN$(_ROR(c, 5))
_ECHO _ROR(d, 1); ":"; _BIN$(_ROR(d, 5))

_ECHO "Rotating left past size"
_ECHO _ROL(a, 1); ":"; _BIN$(_ROL(a, 9))
_ECHO _ROL(b, 1); ":"; _BIN$(_ROL(b, 17))
_ECHO _ROL(c, 1); ":"; _BIN$(_ROL(c, 33))
_ECHO _ROL(d, 1); ":"; _BIN$(_ROL(d, 65))

_ECHO "Rotating right past size"
_ECHO _ROR(a, 1); ":"; _BIN$(_ROR(a, 9))
_ECHO _ROR(b, 1); ":"; _BIN$(_ROR(b, 17))
_ECHO _ROR(c, 1); ":"; _BIN$(_ROR(c, 33))
_ECHO _ROR(d, 1); ":"; _BIN$(_ROR(d, 65))

_ECHO "Rotating left by -5"
_ECHO _ROL(a, 1); ":"; _BIN$(_ROL(a, -5))
_ECHO _ROL(b, 1); ":"; _BIN$(_ROL(b, -5))
_ECHO _ROL(c, 1); ":"; _BIN$(_ROL(c, -5))
_ECHO _ROL(d, 1); ":"; _BIN$(_ROL(d, -5))

_ECHO "Rotating right by -5"
_ECHO _ROR(a, 1); ":"; _BIN$(_ROR(a, -5))
_ECHO _ROR(b, 1); ":"; _BIN$(_ROR(b, -5))
_ECHO _ROR(c, 1); ":"; _BIN$(_ROR(c, -5))
_ECHO _ROR(d, 1); ":"; _BIN$(_ROR(d, -5))


DIM e AS _BYTE
DIM f AS INTEGER
DIM g AS LONG
DIM h AS _INTEGER64

e = -128
f = -32768
g = -2147483648
h = -9223372036854775808

_ECHO "*** Signed values ***"
_ECHO e; ":"; _BIN$(e)
_ECHO f; ":"; _BIN$(f)
_ECHO g; ":"; _BIN$(g)
_ECHO h; ":"; _BIN$(h)

_ECHO "Rotating left by 5"
_ECHO _ROL(e, 1); ":"; _BIN$(_ROL(e, 5))
_ECHO _ROL(f, 1); ":"; _BIN$(_ROL(f, 5))
_ECHO _ROL(g, 1); ":"; _BIN$(_ROL(g, 5))
_ECHO _ROL(h, 1); ":"; _BIN$(_ROL(h, 5))

_ECHO "Rotating right by 5"
_ECHO _ROR(e, 1); ":"; _BIN$(_ROR(e, 5))
_ECHO _ROR(f, 1); ":"; _BIN$(_ROR(f, 5))
_ECHO _ROR(g, 1); ":"; _BIN$(_ROR(g, 5))
_ECHO _ROR(h, 1); ":"; _BIN$(_ROR(h, 5))

_ECHO "Rotating left past size"
_ECHO _ROL(e, 1); ":"; _BIN$(_ROL(e, 9))
_ECHO _ROL(f, 1); ":"; _BIN$(_ROL(f, 17))
_ECHO _ROL(g, 1); ":"; _BIN$(_ROL(g, 33))
_ECHO _ROL(h, 1); ":"; _BIN$(_ROL(h, 65))

_ECHO "Rotating right past size"
_ECHO _ROR(e, 1); ":"; _BIN$(_ROR(e, 9))
_ECHO _ROR(f, 1); ":"; _BIN$(_ROR(f, 17))
_ECHO _ROR(g, 1); ":"; _BIN$(_ROR(g, 33))
_ECHO _ROR(h, 1); ":"; _BIN$(_ROR(h, 65))

_ECHO "Rotating left by -5"
_ECHO _ROL(e, 1); ":"; _BIN$(_ROL(e, -5))
_ECHO _ROL(f, 1); ":"; _BIN$(_ROL(f, -5))
_ECHO _ROL(g, 1); ":"; _BIN$(_ROL(g, -5))
_ECHO _ROL(h, 1); ":"; _BIN$(_ROL(h, -5))

_ECHO "Rotating right by -5"
_ECHO _ROR(e, 1); ":"; _BIN$(_ROR(e, -5))
_ECHO _ROR(f, 1); ":"; _BIN$(_ROR(f, -5))
_ECHO _ROR(g, 1); ":"; _BIN$(_ROR(g, -5))
_ECHO _ROR(h, 1); ":"; _BIN$(_ROR(h, -5))


_ECHO "*** Rotating some numeric literals left by 5 ***"
_ECHO 240~%%; ":"; _BIN$(_ROL(240~%%, 5))
_ECHO 65280~%; ":"; _BIN$(_ROL(65280~%, 5))
_ECHO 4294901760~&; ":"; _BIN$(_ROL(4294901760~&, 5))
_ECHO 18446744069414584320~&&; ":"; _BIN$(_ROL(18446744069414584320~&&, 5))

_ECHO "*** Rotating some numeric literals right by 5 ***"
_ECHO 240~%%; ":"; _BIN$(_ROR(240~%%, 5))
_ECHO 65280~%; ":"; _BIN$(_ROR(65280~%, 5))
_ECHO 4294901760~&; ":"; _BIN$(_ROR(4294901760~&, 5))
_ECHO 18446744069414584320~&&; ":"; _BIN$(_ROR(18446744069414584320~&&, 5))

SYSTEM

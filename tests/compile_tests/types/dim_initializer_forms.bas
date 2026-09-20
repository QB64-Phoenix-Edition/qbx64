$CONSOLE:ONLY

DIM i AS INTEGER = 20
DIM AS LONG b = 100
DIM fname AS STRING = "screen.png"
DIM AS SINGLE x = 34.2, y = 45.5, z = 56.3
DIM s AS STRING = "Hello", n AS LONG = -45, c AS _BYTE = 32

' Additional DIM forms
DIM dflt = 77
DIM AS INTEGER p = -12, q = 7
DIM fixed AS STRING * 5 = "QB"

_ECHO "i=" + _TOSTR$(i)
_ECHO "b=" + _TOSTR$(b)
_ECHO "fname=" + fname
_ECHO "xyz=" + _TOSTR$(x) + "," + _TOSTR$(y) + "," + _TOSTR$(z)
_ECHO "s,n,c=" + s + "," + _TOSTR$(n) + "," + _TOSTR$(c)
_ECHO "dflt,p,q=" + _TOSTR$(dflt) + "," + _TOSTR$(p) + "," + _TOSTR$(q)
_ECHO "fixed='" + fixed + "'"

_ECHO "PRINT plain:" + s + "," + fname
_ECHO USING "PRINT USING b=####"; b
_ECHO "_ECHO z=" + _TOSTR$(z)

SYSTEM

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

PRINT "i=" + _TOSTR$(i)
PRINT "b=" + _TOSTR$(b)
PRINT "fname=" + fname
PRINT "xyz=" + _TOSTR$(x) + "," + _TOSTR$(y) + "," + _TOSTR$(z)
PRINT "s,n,c=" + s + "," + _TOSTR$(n) + "," + _TOSTR$(c)
PRINT "dflt,p,q=" + _TOSTR$(dflt) + "," + _TOSTR$(p) + "," + _TOSTR$(q)
PRINT "fixed='" + fixed + "'"

PRINT "PRINT plain:" + s + "," + fname
PRINT USING "PRINT USING b=####"; b
_ECHO "_ECHO z=" + _TOSTR$(z)

SYSTEM

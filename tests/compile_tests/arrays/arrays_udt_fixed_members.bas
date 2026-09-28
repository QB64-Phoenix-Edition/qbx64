'$CONSOLE:ONLY

' Test UDTs with fixed array member fields
TYPE Point3D
    coords(0 TO 2) AS LONG
    ptName AS STRING * 10
END TYPE

DIM p AS Point3D
p.coords(0) = 10
p.coords(1) = 20
p.coords(2) = 30
p.ptName = "Origin"
PRINT "UDT array field:", p.coords(0), p.coords(1), p.coords(2)

REM Test array of UDTs with fixed array members
TYPE Matrix3x3
    values(0 TO 2, 0 TO 2) AS LONG
END TYPE

DIM mat AS Matrix3x3
mat.values(0, 0) = 1
mat.values(1, 1) = 5
mat.values(2, 2) = 9
PRINT "UDT 2D array field:", mat.values(0, 0), mat.values(1, 1), mat.values(2, 2)

SYSTEM

' Main translation unit: declares procedures with AS ANY, refined by UDT calls.
TYPE XYPoint
    x AS LONG
    y AS LONG
END TYPE

DECLARE SUB ProcessPoint (pt AS ANY)
DECLARE SUB ProcessPoints (pts() AS ANY)

DIM myPt AS XYPoint
myPt.x = 42
myPt.y = 84
ProcessPoint myPt

DIM myPts(2) AS XYPoint
myPts(1).x = 100
myPts(1).y = 200
myPts(2).x = 300
myPts(2).y = 400
ProcessPoints myPts()
SYSTEM

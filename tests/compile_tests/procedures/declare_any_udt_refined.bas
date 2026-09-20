' Single-TU UDT-scoped AS ANY refinement.
' DECLARE uses AS ANY for the UDT param; the SUB definition provides the concrete type.
' The call site passes a concrete UDT variable, which refines the declaration.
TYPE Point
    x AS LONG
    y AS LONG
END TYPE

DECLARE SUB PrintPoint(p AS ANY)

DIM pt AS Point
pt.x = 10
pt.y = 20
PrintPoint pt
PRINT "done"

SUB PrintPoint(p AS Point)
    PRINT p.x; p.y
END SUB

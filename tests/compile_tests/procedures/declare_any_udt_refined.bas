' Single-TU UDT-scoped AS ANY refinement.
' DECLARE uses AS ANY for the UDT param; the SUB definition provides the concrete type.
' The call site passes a concrete UDT variable, which refines the declaration.
TYPE Point2D
    x AS LONG
    y AS LONG
END TYPE

DECLARE SUB PrintPoint(p AS ANY)

DIM pt AS Point2D
pt.x = 10
pt.y = 20
PrintPoint pt
_ECHO "done"

SYSTEM

SUB PrintPoint(p AS Point2D)
    _ECHO p.x; p.y
END SUB

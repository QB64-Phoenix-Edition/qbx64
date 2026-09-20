' Secondary translation unit defining procedures with concrete UDT parameters.
TYPE XYPoint
    x AS LONG
    y AS LONG
END TYPE

SUB ProcessPoint (pt AS XYPoint)
    PRINT pt.x; pt.y
END SUB

SUB ProcessPoints (pts() AS XYPoint)
    PRINT pts(1).x; pts(1).y
    PRINT pts(2).x; pts(2).y
END SUB

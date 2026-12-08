$CONSOLE:ONLY

DIM SHARED hitCount AS LONG

GOTO MainLabel
_ECHO "jump failed"
mainlabel: _ECHO "jump reached"
CALL MainLabel: _ECHO "explicit call"
ExerciseLabels
_ECHO LTRIM$(STR$(hitCount))
SYSTEM

SUB ExerciseLabels
    LocalLabel: LocalLabel
    OptionalTask: _ECHO "optional label"
    RequiredTask: _ECHO "required label"
    ValueFn: _ECHO "function label"
END SUB

SUB MainLabel
    hitCount = hitCount + 1
END SUB

SUB LocalLabel
    hitCount = hitCount + 2
END SUB

SUB OptionalTask (BYVAL amount AS LONG = 10)
    hitCount = hitCount + amount
END SUB

SUB RequiredTask (BYVAL amount AS LONG, BYVAL extraAmount AS LONG = 1)
    hitCount = hitCount + amount + extraAmount
END SUB

FUNCTION ValueFn
    ValueFn = 0
END FUNCTION

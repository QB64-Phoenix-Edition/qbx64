$CONSOLE:ONLY

DIM SHARED conditionCalls AS INTEGER, branchCalls AS INTEGER
DIM a AS INTEGER, b AS INTEGER
DIM leftText AS STRING, rightText AS STRING
a = 2: b = 3

Bump _IIF(1 = 1, 2, Unselected%())
CALL Bump(_IIF(Choose%(-1), a, b))
_ECHO "variables " + LTRIM$(STR$(a)) + "," + LTRIM$(STR$(b))

CALL Bump(Slot(a))
CALL Bump(_IIF(-1, Slot(a), b))
_ECHO "slot " + LTRIM$(STR$(Slot(a)))
CALL Bump(Slot(_IIF(-1, a, b)))
_ECHO "nested slot " + LTRIM$(STR$(Slot(a)))

_ECHO "function " + LTRIM$(STR$(PlusOne&(_IIF(Choose%(0), Unselected%(), Selected%()))))
_ECHO "evaluations " + LTRIM$(STR$(conditionCalls)) + "," + LTRIM$(STR$(branchCalls))

leftText = "left": rightText = "right"
ChangeText _IIF(0, leftText, rightText)
_ECHO "text " + leftText + "," + rightText
ReadValue _IIF(-1, a, b)
SYSTEM

SUB Bump (n AS INTEGER)
    n = n + 10
    _ECHO "bump " + LTRIM$(STR$(n))
END SUB

FUNCTION Slot (sourceValue AS INTEGER) BYREF AS INTEGER
END FUNCTION

FUNCTION Choose% (BYVAL testValue AS INTEGER)
    conditionCalls = conditionCalls + 1
    Choose% = testValue
END FUNCTION

FUNCTION Selected%
    branchCalls = branchCalls + 1
    Selected% = 4
END FUNCTION

FUNCTION Unselected%
    SYSTEM 1
END FUNCTION

FUNCTION PlusOne& (n AS LONG)
    n = n + 1
    PlusOne& = n
END FUNCTION

SUB ChangeText (s AS STRING)
    s = s + " changed"
    _ECHO s
END SUB

SUB ReadValue (CONST BYREF n AS INTEGER)
    _ECHO "const " + LTRIM$(STR$(n))
END SUB

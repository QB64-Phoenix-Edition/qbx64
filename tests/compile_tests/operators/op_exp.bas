$CONSOLE:ONLY
_DEFINE A-Z AS LONG
OPTION _EXPLICIT

DIM AS LONG x

_ECHO 1 OR 2
_ECHO 3 AND 1
_ECHO NOT 2
_ECHO 2 XOR 3
_ECHO 10 EQV 5
_ECHO 20 IMP 50

_ECHO 20 MOD 3
_ECHO 2 + 3
_ECHO 2 - 3
_ECHO 6 / 3
_ECHO 7 \ 3
_ECHO 7 * 20
_ECHO 3 ^ 10

x = 20
_ECHO -x

_ECHO 2 = 2
_ECHO 2 <> 3
_ECHO 2 <> 3
_ECHO 2 <= 3
_ECHO 2 <= 3
_ECHO 2 >= 3
_ECHO 2 >= 3
_ECHO 2 > 3
_ECHO 2 < 3

' The left side which has no parens to indicate order should still equal the
' right side which has parens to enforce order.
_ECHO (2 ^ 2 * 2) = ((2 ^ 2) * 2)
_ECHO (2 ^ 2 + 2) = ((2 ^ 2) + 2)
_ECHO (NOT 2 + 3) = (NOT (2 + 3))
_ECHO (-2 ^ 2) = (-(2 ^ 2))
_ECHO (NOT 2 ^ 3) = (NOT (2 ^ 3))
_ECHO (3 * 6 / 2) = ((3 * 6) / 2)
_ECHO (3 * 10 \ 3) = ((3 * 10) \ 3)

' Many levels of parens
_ECHO (2 ^ (3 * (4 - (2 - (10 / (20 / 2))))))

CONST foo = "foo"
CONST bar = "bar"
_ECHO foo + bar

' Combos
x = 1
_ECHO NOT (x = 0) AND (x <> -1)
_ECHO NOT (x = 0) _ANDALSO (x <> -1)
_ECHO _NEGATE (x = 0) AND (x <> -1)
_ECHO _NEGATE (x = 0) _ANDALSO (x <> -1)

x = 0
_ECHO (3 * 2) + (4 - 2) / (5 ^ 2) < 5 AND NOT (x = 0)
_ECHO (3 * 2) + (4 - 2) / (5 ^ 2) < 5 AND _NEGATE (x = 0)

CONST A = -100
CONST B = -10
CONST D = 10
CONST E = 100

' More NOT & _NEGATE tests
x = -1
_ECHO NOT A
_ECHO NOT D
_ECHO NOT x
x = 0
_ECHO NOT x
x = 1
_ECHO NOT x

x = -1
_ECHO _NEGATE A
_ECHO _NEGATE D
_ECHO _NEGATE x
x = 0
_ECHO _NEGATE x
x = 1
_ECHO _NEGATE x

x = 1000
_ECHO NOT x > 2000 OR E = GetValue(123456)
_ECHO NOT x > 2000 AND E <> GetValue(123456)

_ECHO NOT x > 2000 _ORELSE E = GetValue(123456)
_ECHO NOT x > 2000 _ANDALSO E <> GetValue(123456)

x = 0
x = _NEGATE (_NEGATE (_NEGATE (_NEGATE x)))

IF _NEGATE GetValue(x) THEN
    _ECHO "_NEGATE: Test passed."
ELSE
    _ECHO "_NEGATE: Test failed."
END IF

IF GetValue(D) < 0 _ANDALSO GetValue(E) < 0 THEN
    _ECHO "_ANDALSO: Test failed."
ELSE
    _ECHO "_ANDALSO: Test passed."
END IF

IF GetValue(A) < 0 _ORELSE GetValue(B) < 0 THEN
    _ECHO "_ORELSE: Test passed."
ELSE
    _ECHO "_ORELSE: Test failed."
END IF

x = 0
x = NOT (NOT (NOT (NOT x)))

IF NOT GetValue(x) THEN
    _ECHO "NOT: Test passed."
ELSE
    _ECHO "NOT: Test failed."
END IF

IF GetValue(D) < 0 AND GetValue(E) < 0 THEN
    _ECHO "AND: Test failed."
ELSE
    _ECHO "AND: Test passed."
END IF

IF GetValue(A) < 0 OR GetValue(B) < 0 THEN
    _ECHO "OR: Test passed."
ELSE
    _ECHO "OR: Test failed."
END IF

SYSTEM

FUNCTION GetValue& (x AS LONG)
    _ECHO "Function called for value:"; x
    GetValue = x
END FUNCTION

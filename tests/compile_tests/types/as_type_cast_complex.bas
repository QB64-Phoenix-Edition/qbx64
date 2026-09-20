$CONSOLE:ONLY
OPTION _EXPLICIT

DIM SHARED PassCount AS LONG
DIM SHARED FailCount AS LONG

DIM x AS SINGLE
x = 1.9
DIM y AS SINGLE
y = 1.1
DIM a AS LONG
DIM b AS LONG

' Basic cast truncates toward zero.
CheckLong "basic integer cast", 300.5 AS INTEGER, 300
CheckLong "basic long cast", -7.8 AS LONG, -7

' Cast binds tighter than arithmetic: `x + y AS LONG` is `x + (y AS LONG)`.
a = x + y AS LONG
CheckLong "postfix precedence add", a, 2

' `x AS LONG + y` is `(x AS LONG) + y`.
a = x AS LONG + y
CheckLong "postfix precedence cast first", a, 2

' Parenthesized whole expression still works.
a = (x + y) AS LONG
CheckLong "parenthesized whole cast", a, 3

' Cast of function call result.
CheckLong "function result cast", Foo(x), 1

' Cast inside a function argument.
CheckLong "cast in argument", Bar(x AS LONG), 2

' Cast in IF condition.
IF (x AS LONG) > 1 THEN
    CheckTrue "cast in condition true", 0
ELSE
    CheckTrue "cast in condition false", -1
END IF

' Cast of boolean expression.
a = (x > 1) AS INTEGER
CheckLong "boolean to integer cast", a, -1

' Nested casts.
a = ((x + y) AS SINGLE) AS LONG
CheckLong "nested cast", a, 3

' Cast with unary minus.
a = -y AS LONG
CheckLong "unary minus with cast", a, -1

' Unary minus applies after the postfix cast.
a = -1.5 AS _UNSIGNED INTEGER
CheckLong "unary minus after unsigned cast", a, -1

' Cast in array index expression.
DIM arr(0 TO 1) AS SINGLE
arr(0) = 7.8
arr(1) = 2.1
a = (arr(0) - arr(1)) AS LONG
CheckLong "cast with array", a, 5

' Cast to unsigned type with a negative value.
a = (-1.5) AS _UNSIGNED INTEGER
CheckLong "unsigned integer cast", a, 65535

' Cast to byte wraps/truncates.
a = 300 AS _UNSIGNED _BYTE
CheckLong "byte cast", a, 44

FinishTest
SYSTEM

FUNCTION Foo (BYVAL n AS SINGLE) AS LONG
    Foo = n AS LONG
END FUNCTION

FUNCTION Bar (BYVAL n AS LONG) AS LONG
    Bar = n + 1
END FUNCTION

SUB CheckTrue (BYVAL label AS STRING, BYVAL condition AS LONG)
    IF condition THEN
        PassCount = PassCount + 1
    ELSE
        FailCount = FailCount + 1
        _ECHO "FAIL:"; label
    END IF
END SUB

SUB CheckLong (BYVAL label AS STRING, BYVAL actual AS LONG, BYVAL expected AS LONG)
    IF actual = expected THEN
        PassCount = PassCount + 1
    ELSE
        FailCount = FailCount + 1
        _ECHO "FAIL:"; label; " expected="; expected; " actual="; actual
    END IF
END SUB

SUB FinishTest
    IF FailCount = 0 THEN
        _ECHO "RESULT: PASS"
    ELSE
        _ECHO "RESULT: FAIL"; FailCount; "failure(s)"
    END IF
END SUB

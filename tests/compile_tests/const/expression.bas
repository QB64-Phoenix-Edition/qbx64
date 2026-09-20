$CONSOLE:ONLY

CONST const__OR = 1 OR 2
CONST const__AND = 3 AND 1
CONST const__NOT = NOT 2
CONST const__XOR = 2 XOR 3
CONST const__EQV = 10 EQV 5
CONST const__IMP = 20 IMP 50

CONST const__mod = 20 MOD 3
CONST const__add = 2 + 3
CONST const__sub = 2 - 3
CONST const__div = 6 / 3
CONST const__idiv = 7 \ 3
CONST const__mult = 7 * 20
CONST const_pow = 3 ^ 10

CONST const__negate = -20

CONST const__eq = 2 = 2
CONST const__neq = 2 <> 3
CONST const__neq2 = 2 >< 3
CONST const__leq = 2 <= 3
CONST const__leq2 = 2 =< 3
CONST const__geq = 2 >= 3
CONST const__geq2 = 2 => 3
CONST const__gt = 2 > 3
CONST const__lt = 2 < 3

' The left side which has no parens to indicate order should still equal the
' right side which has parens to enforce order.
CONST const__oporder1 = (2 ^ 2 * 2) = ((2 ^ 2) * 2)
CONST const__oporder2 = (2 ^ 2 + 2) = ((2 ^ 2) + 2)
CONST const__oporder3 = (NOT 2 + 3) = (NOT (2 + 3))
CONST const__oporder4 = (-2 ^ 2) = (-(2 ^ 2))
CONST const__oporder5 = (NOT 2 ^ 3) = (NOT (2 ^ 3))
CONST const__oporder6 = (3 * 6 / 2) = ((3 * 6) / 2)
CONST const__oporder7 = (3 * 10 \ 3) = ((3 * 10) \ 3)

' Many levels of parens
CONST const__parens = (2 ^ (3 * (4 - (2 - (10 / (20 / 2))))))

CONST const__str = "foobar"
CONST const__str2 = "foobar" + "foobar2"
CONST const__str3 = const__str + const__str2
CONST const__str4 = (const__str + (const__str2))

CONST const__unsignedint = 2~&& * 5~&&

CONST const__division_floating = 1& / 5&

CONST const__negate_floating = -.25!

_ECHO const__OR
_ECHO const__AND
_ECHO const__NOT
_ECHO const__XOR
_ECHO const__EQV
_ECHO const__IMP

_ECHO const__mod
_ECHO const__add
_ECHO const__sub
_ECHO const__div
_ECHO const__idiv
_ECHO const__mult
_ECHO const_pow

_ECHO const__negate

_ECHO const__eq
_ECHO const__neq
_ECHO const__neq2
_ECHO const__leq
_ECHO const__leq2
_ECHO const__geq
_ECHO const__geq2
_ECHO const__gt
_ECHO const__lt

_ECHO const__oporder1
_ECHO const__oporder2
_ECHO const__oporder3
_ECHO const__oporder4
_ECHO const__oporder5
_ECHO const__oporder6
_ECHO const__oporder7

_ECHO const__parens

_ECHO const__str
_ECHO const__str2
_ECHO const__str3
_ECHO const__str4

_ECHO const__unsignedint

_ECHO const__division_floating

_ECHO const__negate_floating

SYSTEM

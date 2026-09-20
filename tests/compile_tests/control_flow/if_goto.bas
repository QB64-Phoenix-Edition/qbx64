$CONSOLE:ONLY

_ECHO "Testing IF...GOTO"
x% = 10

IF x% > 5 GOTO big_number
_ECHO "x is small or equal to 5"
GOTO done

big_number:
_ECHO "x is greater than 5"

done:
_ECHO "Program ending"

SYSTEM

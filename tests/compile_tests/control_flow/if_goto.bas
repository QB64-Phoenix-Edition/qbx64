$CONSOLE:ONLY

PRINT "Testing IF...GOTO"
x% = 10

IF x% > 5 GOTO big_number
PRINT "x is small or equal to 5"
GOTO done

big_number:
PRINT "x is greater than 5"

done:
PRINT "Program ending"

SYSTEM

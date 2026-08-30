OPTION _EXPLICIT
DIM x AS SINGLE
x = 2.4
ON x GOSUB one, two, three
PRINT "Done"
SYSTEM

one:
PRINT "One"
RETURN

two:
PRINT "Two"
RETURN

three:
PRINT "Three"
RETURN

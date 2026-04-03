$CONSOLE:ONLY

PRINT "Testing ON...GOTO"
choice% = 2

ON choice% GOTO option1, option2, option3

PRINT "This should not print"
SYSTEM

option1:
PRINT "You chose option 1"
SYSTEM

option2:
PRINT "You chose option 2"
SYSTEM

option3:
PRINT "You chose option 3"
SYSTEM

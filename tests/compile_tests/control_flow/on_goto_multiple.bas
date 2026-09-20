$CONSOLE:ONLY

_ECHO "Testing ON...GOTO"
choice% = 2

ON choice% GOTO option1, option2, option3

_ECHO "This should not print"
SYSTEM

option1:
_ECHO "You chose option 1"
SYSTEM

option2:
_ECHO "You chose option 2"
SYSTEM

option3:
_ECHO "You chose option 3"
SYSTEM

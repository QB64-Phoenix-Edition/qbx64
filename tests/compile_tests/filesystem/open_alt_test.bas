$CONSOLE:ONLY
OPEN "O", #1, "test.txt"
PRINT #1, "Hello"
CLOSE #1

OPEN "I", 1, "test.txt"
INPUT #1, A$
CLOSE #1
KILL "test.txt"

PRINT A$
SYSTEM

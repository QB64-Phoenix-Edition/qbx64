$CONSOLE:ONLY
OPTION _EXPLICIT
DEFINT R

DIM moduleIndex AS INTEGER
DIM total AS INTEGER
FOR moduleIndex% = 1 TO 2
    total = total + moduleIndex
NEXT moduleIndex
_ECHO "Module " + LTRIM$(STR$(moduleIndex)) + " " + LTRIM$(STR$(total))

DIM reverseIndex%
FOR reverseIndex = 2 TO 1 STEP -1
NEXT reverseIndex%
_ECHO "Reverse " + LTRIM$(STR$(reverseIndex%))

DIM typedIndex%, typedIndex&
typedIndex& = 73
FOR typedIndex% = 1 TO 2
NEXT
_ECHO "Distinct " + LTRIM$(STR$(typedIndex%)) + " " + LTRIM$(STR$(typedIndex&))

DIM rowIndex AS INTEGER, columnIndex AS INTEGER
total = 0
FOR rowIndex% = 1 TO 2
100 FOR columnIndex% = 1 TO 3
    total = total + 1
110 NEXT COLUMNINDEX, ROWINDEX
_ECHO "Grouped " + LTRIM$(STR$(total)) + " " + LTRIM$(STR$(rowIndex)) + " " + LTRIM$(STR$(columnIndex))
SYSTEM

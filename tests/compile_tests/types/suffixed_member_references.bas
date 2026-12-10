$CONSOLE:ONLY
OPTION _EXPLICIT

TYPE PartRecord
    slot AS LONG
    labelText AS STRING
    tag AS STRING * 3
    mask AS _UNSIGNED _BIT * 3
END TYPE

TYPE ParentRecord
    children(1 TO 2) AS PartRecord
    marks(2 TO 4) AS INTEGER
END TYPE

DIM bundle AS ParentRecord
DIM plain.tag AS STRING * 3
DIM plain.values(2 TO 4) AS INTEGER
bundle.children(2).slot& = 17
bundle.children(2).labelText$ = "name"
bundle.children(2).tag$ = "ABCDE"
bundle.children(2).mask~`3 = 5
bundle.marks%(3) = 19
plain.tag$ = "ABCDE"
plain.values%(3) = 4

_ECHO LTRIM$(STR$(bundle.children(2).slot)) + "," + LTRIM$(STR$(bundle.children(2).mask))
_ECHO bundle.children(2).labelText + ",[" + bundle.children(2).tag$3 + "]"
_ECHO LTRIM$(STR$(LBOUND(bundle.marks%))) + "," + LTRIM$(STR$(bundle.marks(3)))
_ECHO LTRIM$(STR$(LEN(PartRecord.tag$3)))
_ECHO "[" + plain.tag + "]," + LTRIM$(STR$(plain.values(3)))

ERASE bundle.marks%
_ECHO LTRIM$(STR$(bundle.marks(3)))
SYSTEM

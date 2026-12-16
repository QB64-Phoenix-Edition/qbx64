$CONSOLE:ONLY
OPTION _EXPLICIT
DIM x AS LONG, replacement AS LONG, byteValue AS _UNSIGNED _BYTE
DIM address AS _UNSIGNED _OFFSET, nullAddress AS _OFFSET
DIM m AS _MEM, part AS _MEM, emptyBlock AS _MEM

x = 7
m = _MEM(_OFFSET(x), 4)
_ECHO LTRIM$(STR$(_MEMGET (m, m.OFFSET, LONG)))
IF m.OFFSET <> _OFFSET(x) OR m.SIZE <> 4 OR m.ELEMENTSIZE <> 1 THEN SYSTEM 1
IF m.TYPE <> 16384 OR m.IMAGE <> -1 OR m.SOUND <> 0 THEN SYSTEM 1
replacement = 42
_MEMPUT m, m.OFFSET, replacement
_MEMFREE m
_ECHO LTRIM$(STR$(x))

address = _OFFSET(x)
part = _MEM(address + 1, 2.5)
IF part.OFFSET <> address + 1 OR part.SIZE <> 2 THEN SYSTEM 1
byteValue = 23
_MEMPUT part, part.OFFSET + 1, byteValue
IF _MEMGET (part, part.OFFSET + 1, _UNSIGNED _BYTE) <> 23 THEN SYSTEM 1
_MEMFREE part

part = _MEM(address, 3.5)
IF part.SIZE <> 4 THEN SYSTEM 1
emptyBlock = _MEM(nullAddress, 0)
IF _MEMEXISTS(emptyBlock) <> -1 OR emptyBlock.SIZE <> 0 THEN SYSTEM 1
_MEMCOPY emptyBlock, emptyBlock.OFFSET, 0 TO part, part.OFFSET
_MEMFREE emptyBlock
_MEMFREE part
_ECHO "View metadata, rounding, and empty ranges OK"
SYSTEM

$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED lastErr AS LONG
DIM x AS LONG, result AS LONG
DIM rawBlock AS _MEM, rawCopy AS _MEM, independentBlock AS _MEM
DIM ownedBlock AS _MEM, ownedCopy AS _MEM
DIM typedBlock AS _MEM, typedCopy AS _MEM

x = 7
rawBlock = _MEM(_OFFSET(x), LEN(x))
independentBlock = _MEM(_OFFSET(x), LEN(x))
rawCopy = rawBlock
_MEMFREE rawBlock
IF _MEMEXISTS(rawBlock) OR _MEMEXISTS(rawCopy) THEN SYSTEM 1
IF _MEMEXISTS(independentBlock) <> -1 OR x <> 7 THEN SYSTEM 1

ON ERROR GOTO CaptureError
lastErr = 0
result = _MEMGET (rawCopy, rawCopy.OFFSET, LONG)
_ECHO "Read through freed copy " + LTRIM$(STR$(lastErr))
lastErr = 0
_MEMPUT rawCopy, rawCopy.OFFSET, 1 AS LONG
_ECHO "Write through freed copy " + LTRIM$(STR$(lastErr))
lastErr = 0
_MEMFILL rawCopy, rawCopy.OFFSET, LEN(x), 0 AS _BYTE
_ECHO "Fill through freed copy " + LTRIM$(STR$(lastErr))
lastErr = 0
_MEMCOPY rawCopy, rawCopy.OFFSET, LEN(x) TO independentBlock, independentBlock.OFFSET
_ECHO "Copy from freed copy " + LTRIM$(STR$(lastErr))
lastErr = 0
_MEMFREE rawCopy
_ECHO "Free through freed copy " + LTRIM$(STR$(lastErr))
IF x <> 7 THEN SYSTEM 1

rawBlock = _MEM(_OFFSET(x), LEN(x))
IF _MEMEXISTS(rawCopy) OR _MEMEXISTS(rawBlock) <> -1 THEN SYSTEM 1
_MEMFREE independentBlock
IF _MEMEXISTS(rawBlock) <> -1 THEN SYSTEM 1
_MEMFREE rawBlock

ownedBlock = _MEMNEW(LEN(x))
ownedCopy = ownedBlock
_MEMPUT ownedCopy, ownedCopy.OFFSET, x
IF _MEMGET (ownedBlock, ownedBlock.OFFSET, LONG) <> 7 THEN SYSTEM 1
_MEMFREE ownedCopy
IF _MEMEXISTS(ownedBlock) OR _MEMEXISTS(ownedCopy) THEN SYSTEM 1
lastErr = 0
_MEMFREE ownedBlock
_ECHO "Free through released allocation copy " + LTRIM$(STR$(lastErr))

typedBlock = _MEM(x)
typedCopy = typedBlock
_MEMFREE typedBlock
IF _MEMEXISTS(typedCopy) <> -1 THEN SYSTEM 1
_MEMFREE typedCopy
ON ERROR GOTO 0
_ECHO "Descriptor lifetimes OK"
SYSTEM

CaptureError:
lastErr = ERR
RESUME NEXT

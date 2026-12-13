$CONSOLE:ONLY

TYPE AddrRecord
    value AS INTEGER
END TYPE

DIM a AS INTEGER, b AS INTEGER, savedValue AS INTEGER
DIM items(0 TO 2) AS INTEGER
DIM itemRecord AS AddrRecord
DIM dotted.value AS INTEGER
DIM p AS _OFFSET

a = 2: b = 3
p = _IIF(-1, _OFFSET(a), _OFFSET(b))
IF p <> _OFFSET(a) THEN SYSTEM 1
p = _IIF(0, VARPTR(a), VARPTR(b))
IF p <> _OFFSET(b) THEN SYSTEM 1

savedValue = _IIF(-1, a, b)
IF savedValue <> 2 OR _OFFSET((savedValue)) <> VARPTR(savedValue) THEN SYSTEM 1
IF _OFFSET(items(1)) <> VARPTR(items(1)) THEN SYSTEM 1
IF _OFFSET(itemRecord.value) <> VARPTR(itemRecord.value) THEN SYSTEM 1
IF _OFFSET(dotted.value) <> VARPTR(dotted.value) THEN SYSTEM 1
IF VARPTR$(itemRecord.value) <> VARPTR$((itemRecord.value)) THEN SYSTEM 1
IF _OFFSET(RefSlot()) <> VARPTR(RefSlot()) THEN SYSTEM 1
CALL VerifyAddress(a, _OFFSET(a))
_ECHO "storage operands"
SYSTEM

FUNCTION RefSlot BYREF AS INTEGER
END FUNCTION

SUB VerifyAddress (CONST BYREF n AS INTEGER, BYVAL expected AS _OFFSET)
    IF _OFFSET(n) <> expected THEN SYSTEM 1
END SUB

$CONSOLE:ONLY
' INTERRUPT and INTERRUPTX are legacy DOS statements that access computer interrupt registers.
' In QBX64 they are accepted for compatibility but are no-ops on modern platforms.
TYPE RegType
    AX AS INTEGER
    BX AS INTEGER
    CX AS INTEGER
    DX AS INTEGER
    BP AS INTEGER
    SI AS INTEGER
    DI AS INTEGER
    FLAGS AS INTEGER
END TYPE
DIM inregs AS RegType, outregs AS RegType
CALL INTERRUPT(33, inregs, outregs)
INTERRUPT 33, inregs, outregs
CALL INTERRUPTX(33, inregs, outregs)
INTERRUPTX 33, inregs, outregs
_ECHO "PASS"
SYSTEM

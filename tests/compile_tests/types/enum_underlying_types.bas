_ENUM ByteFlags AS _BYTE
    Negative = -10
    Zero = 0
    Positive = 50
END _ENUM

_ENUM LargeFlags AS _INTEGER64
    Low = 1
    High = 4294967296
    Max = 9000000000
END _ENUM

_ENUM ULongFlags AS _UNSIGNED LONG
    MinVal = 0
    MidVal = 2147483648
    MaxVal = 4294967295
END _ENUM

_ENUM BitShiftFlags
    Bit0 = 1
    Bit1 = BitShiftFlags.Bit0 _SHL 1
    Bit2 = BitShiftFlags.Bit1 _SHL 1
END _ENUM

DIM b AS ByteFlags
b = ByteFlags.Negative
_ECHO b; ByteFlags.Positive

DIM l AS LargeFlags
l = LargeFlags.High
_ECHO l; LargeFlags.Max

DIM u AS ULongFlags
u = ULongFlags.MidVal
_ECHO u; ULongFlags.MaxVal

_ECHO BitShiftFlags.Bit0; BitShiftFlags.Bit1; BitShiftFlags.Bit2
SYSTEM

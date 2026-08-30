$CONSOLE:ONLY

' 1. Basic Operator Functionality
IF (2 _SHL 3) <> 16 THEN _MESSAGEBOX "Fail", "SHL failed" : SYSTEM 1
IF (32 _SHR 3) <> 4 THEN _MESSAGEBOX "Fail", "SHR failed" : SYSTEM 1

DIM l AS LONG
l = &H80000000&
IF (l _ROL 1) <> 1 THEN _MESSAGEBOX "Fail", "ROL failed" : SYSTEM 1
IF (1 _ROR 1) <> l THEN _MESSAGEBOX "Fail", "ROR failed" : SYSTEM 1

' 2. Precedence (C++ Style)
' _SHL is lower than +, so 1 _SHL 2 + 3 -> 1 _SHL 5 -> 32
IF (1 _SHL 2 + 3) <> 32 THEN _MESSAGEBOX "Fail", "Precedence vs + failed" : SYSTEM 1

' _SHR is higher than >, so 32 _SHR 2 > 5 -> 8 > 5 -> True (-1)
IF NOT (32 _SHR 2 > 5) THEN _MESSAGEBOX "Fail", "Precedence vs > failed" : SYSTEM 1

' 3. Legacy Function call format
IF _SHL(2, 3) <> 16 THEN _MESSAGEBOX "Fail", "Legacy function SHL failed" : SYSTEM 1

SYSTEM 0

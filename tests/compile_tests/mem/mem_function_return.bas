$Console:Only
' Test that _MEM can be used as a function return type and that the
' returned descriptor is correctly aligned and fully usable.

' Helper: wrap a variable in a _MEM descriptor and return it.
Function GetMem(ByRef v As Long) As _Mem
    GetMem = _Mem(v)
End Function

' Helper: return a _MEM for a fresh local Long — SIZE must be 4.
Function MemOfLong() As _Mem
    Dim x As Long
    MemOfLong = _Mem(x)
End Function

' --- Test 1: function returning _MEM, SIZE and OFFSET fields ---
Dim n As Long
n = 0
Dim m As _Mem
m = GetMem(n)
_Echo "SIZE:"; m.Size              ' 4 (sizeof LONG)
_Echo "OFFSET ok:"; (m.Offset <> 0)   ' -1 (true, non-null pointer)
_MemFree m

' --- Test 2: SIZE from a second function returning _MEM ---
Dim m2 As _Mem
m2 = MemOfLong()
_Echo "LONG SIZE:"; m2.Size        ' 4
_MemFree m2

' --- Test 3: _MEMPUT through a function-returned _MEM ---
Dim target As Long
target = 0
Dim block As _Mem
block = GetMem(target)
_MemPut block, block.Offset, 99999 As Long
_Echo "MEMPUT:"; target            ' 99999
_MemFree block

System

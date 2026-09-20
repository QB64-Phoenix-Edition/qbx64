$CONSOLE:ONLY

' QBX64 extension: _OFFSET and _UNSIGNED _OFFSET constants are allowed.
' QB64-PE rejects these; QBX64 allows them as pointer-sized compile-time values.
CONST signedOffset = 123%&
CONST unsignedOffset = 456~%&

_ECHO signedOffset
_ECHO unsignedOffset
_ECHO signedOffset + 1
_ECHO unsignedOffset + 1

SYSTEM

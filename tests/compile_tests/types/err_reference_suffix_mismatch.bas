$CONSOLE:ONLY
OPTION _EXPLICIT

TYPE PacketRecord
    slot AS LONG
    tag AS STRING * 3
    mask AS _UNSIGNED _BIT * 3
END TYPE

DIM packet AS PacketRecord
_ECHO packet.slot%
_ECHO packet.tag$4
_ECHO packet.mask~`4
SYSTEM

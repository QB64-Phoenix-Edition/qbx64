$CONSOLE:ONLY
OPTION _EXPLICIT
DIM SHARED lastErr AS LONG
ON ERROR GOTO err_handler

DIM uninit AS _MEM
DIM m AS _MEM, n AS _MEM
DIM v AS LONG
m = _MEMNEW(8)
n = _MEMNEW(8)

_ECHO "exists_uninit=" + LTRIM$(STR$(_MEMEXISTS(uninit)))
_ECHO "exists_m=" + LTRIM$(STR$(_MEMEXISTS(m)))

lastErr = 0: _MEMFREE uninit: _ECHO "free_uninit=" + LTRIM$(STR$(lastErr))
lastErr = 0: v = _MEMGET(uninit, 0, LONG): _ECHO "get_uninit=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMPUT m, m.OFFSET + 100, 1 AS LONG: _ECHO "put_oob=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMGET m, m.OFFSET + 6, v: _ECHO "get_oob=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMFILL m, m.OFFSET, -1, 0 AS _BYTE: _ECHO "fill_neg=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY uninit, 0, 4 TO n, n.OFFSET: _ECHO "copy_src_uninit=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY m, m.OFFSET, 4 TO uninit, 0: _ECHO "copy_dst_uninit=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY uninit, 0, 4 TO uninit, 0: _ECHO "copy_both_uninit=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY m, m.OFFSET + 10, 4 TO n, n.OFFSET: _ECHO "copy_src_oob=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY m, m.OFFSET, 4 TO n, n.OFFSET + 10: _ECHO "copy_dst_oob=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY m, m.OFFSET + 10, 4 TO n, n.OFFSET + 10: _ECHO "copy_both_oob=" + LTRIM$(STR$(lastErr))

_MEMFREE m
_ECHO "exists_freed=" + LTRIM$(STR$(_MEMEXISTS(m)))
lastErr = 0: _MEMFREE m: _ECHO "double_free=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMPUT m, 0, 1 AS _BYTE: _ECHO "put_freed=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY m, 0, 4 TO n, n.OFFSET: _ECHO "copy_src_freed=" + LTRIM$(STR$(lastErr))
lastErr = 0: _MEMCOPY n, n.OFFSET, 4 TO m, 0: _ECHO "copy_dst_freed=" + LTRIM$(STR$(lastErr))
_MEMFREE n
lastErr = 0: _MEMCOPY m, 0, 4 TO n, 0: _ECHO "copy_both_freed=" + LTRIM$(STR$(lastErr))
SYSTEM

err_handler:
lastErr = ERR
RESUME NEXT

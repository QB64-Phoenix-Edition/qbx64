SUB Bad (CONST BYREF i%)
    FOR i% = 1 TO 10
    NEXT
END SUB

Bad 1

SUB BadAlias (CONST BYREF idx AS INTEGER)
    FOR idx% = 1 TO 2
    NEXT idx
END SUB

BadAlias 1
SYSTEM

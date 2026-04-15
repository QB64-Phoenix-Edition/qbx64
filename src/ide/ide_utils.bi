$INCLUDEONCE

DIM SHARED __QBX64_CApiInitTried AS _BYTE
DIM SHARED __QBX64_CApiReady AS _BYTE

FUNCTION __QBX64_CStrTrim$ (rawText AS STRING)
    DIM i AS LONG

    FOR i = 1 TO LEN(rawText)
        IF ASC(rawText, i) = 0 THEN
            __QBX64_CStrTrim = LEFT$(rawText, i - 1)
            EXIT FUNCTION
        END IF
    NEXT

    __QBX64_CStrTrim = _TRIM$(rawText)
END FUNCTION

SUB __QBX64_EnsureCompilerApi
    DIM rc AS LONG

    IF __QBX64_CApiInitTried THEN EXIT SUB
    __QBX64_CApiInitTried = _TRUE

    rc = QBC_Initialize
    IF rc = 0 THEN __QBX64_CApiReady = _TRUE
END SUB

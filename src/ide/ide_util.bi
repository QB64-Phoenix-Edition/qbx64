$INCLUDEONCE

'$INCLUDE:'../compiler/qbc_api.bi'

DIM SHARED __QBX64_CApiInitTried AS _BYTE
DIM SHARED __QBX64_CApiReady AS _BYTE
DIM SHARED __QBX64_CApiVersionMajor AS _UNSIGNED LONG
DIM SHARED __QBX64_CApiVersionMinor AS _UNSIGNED LONG
DIM SHARED __QBX64_CApiVersionRevision AS _UNSIGNED LONG
DIM SHARED __QBX64_CApiVersionString AS STRING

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

FUNCTION QBX64_GetVersionInfo$ (part AS LONG)
    IF LEN(__QBX64_CApiVersionString) = 0 THEN
        DIM versionNeeded AS LONG: versionNeeded = QBC_GetVersion("", 0, __QBX64_CApiVersionMajor, __QBX64_CApiVersionMinor, __QBX64_CApiVersionRevision)
        IF versionNeeded > 0 THEN
            __QBX64_CApiVersionString = SPACE$(versionNeeded + 1)
            versionNeeded = QBC_GetVersion(__QBX64_CApiVersionString, LEN(__QBX64_CApiVersionString), __QBX64_CApiVersionMajor, __QBX64_CApiVersionMinor, __QBX64_CApiVersionRevision)
            __QBX64_CApiVersionString = __QBX64_CStrTrim(__QBX64_CApiVersionString)
        END IF
    END IF

    SELECT CASE part
        CASE 1
            QBX64_GetVersionInfo = _TOSTR$(__QBX64_CApiVersionMinor)
        CASE 2
            QBX64_GetVersionInfo = _TOSTR$(__QBX64_CApiVersionRevision)
        CASE 3
            QBX64_GetVersionInfo = _TOSTR$(__QBX64_CApiVersionMajor)
        CASE ELSE
            QBX64_GetVersionInfo = __QBX64_CApiVersionString
    END SELECT
END FUNCTION

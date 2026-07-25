$INCLUDEONCE

DIM SHARED Version_Value AS STRING
DIM SHARED Version_IsCiVersion AS _BYTE
DIM SHARED __Version_IsInitialized AS _BYTE

CONST VERSION_BASE = "4.4.0"

$VERSIONINFO:FILEVERSION#=4,4,0,0
$VERSIONINFO:PRODUCTVERSION#=4,4,0,0

SUB Version_Initialize
    IF __Version_IsInitialized THEN EXIT SUB
    __Version_IsInitialized = _TRUE

    Version_Value = VERSION_BASE
    Version_IsCiVersion = _FALSE

    IF _FILEEXISTS("internal/version.txt") THEN
        DIM versionFile AS LONG: versionFile = FREEFILE
        OPEN "internal/version.txt" FOR INPUT AS #versionFile

        DIM versionLabel AS STRING
        LINE INPUT #versionFile, versionLabel
        CLOSE #versionFile

        Version_Value = Version_Value + versionLabel
        IF LEN(versionLabel) > 0 _ANDALSO versionLabel <> "-UNKNOWN" THEN
            Version_IsCiVersion = _TRUE
        END IF
    END IF
END SUB

FUNCTION Version_GetValue$ ()
    Version_Initialize
    Version_GetValue = Version_Value
END FUNCTION

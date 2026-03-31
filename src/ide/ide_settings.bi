$INCLUDEONCE

' Settings folder management — mirrors gold_source/ide/config/cfg_global.bas approach.
' All IDE persistent data lives under the "settings" subfolder of the QB64-PE install dir.

DIM SHARED IDESettings_Folder AS STRING

FUNCTION IDESettings_PathSep$ ()
    IF INSTR(_OS$, "WIN") > 0 THEN
        IDESettings_PathSep = "\"
    ELSE
        IDESettings_PathSep = "/"
    END IF
END FUNCTION

FUNCTION IDESettings_FilePath$ (fileName AS STRING)
    IDESettings_FilePath = IDESettings_Folder + IDESettings_PathSep + fileName
END FUNCTION

SUB IDESettings_Init
    IDESettings_Folder = _TRIM$(_STARTDIR$)

    DIM sep AS STRING
    sep = IDESettings_PathSep

    ' Strip trailing separator if present
    IF LEN(IDESettings_Folder) > 0 THEN
        IF RIGHT$(IDESettings_Folder, 1) = sep THEN
            IDESettings_Folder = LEFT$(IDESettings_Folder, LEN(IDESettings_Folder) - 1)
        END IF
    END IF

    IDESettings_Folder = IDESettings_Folder + sep + "settings"

    IF NOT _DIREXISTS(IDESettings_Folder) THEN
        MKDIR IDESettings_Folder
    END IF
END SUB

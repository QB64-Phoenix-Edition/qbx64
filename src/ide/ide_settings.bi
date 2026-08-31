$INCLUDEONCE

'$INCLUDE:'ide_config.bi'

' Settings folder management — mirrors gold_source/ide/config/cfg_global.bas approach.
' All IDE persistent data lives under the "settings" subfolder of the QB64-PE install dir.

DIM SHARED IDESettings_Folder AS STRING
DIM SHARED IDESettings_IdeWidth AS LONG
DIM SHARED IDESettings_IdeHeight AS LONG
DIM SHARED IDESettings_IdeTopPosition AS LONG
DIM SHARED IDESettings_IdeLeftPosition AS LONG
DIM SHARED IDESettings_AutoPosition AS _BYTE
DIM SHARED IDESettings_UseGuiDialogs AS _BYTE
DIM SHARED IDESettings_UseFont8 AS _BYTE
DIM SHARED IDESettings_CustomFont AS _BYTE
DIM SHARED IDESettings_CustomFontFile AS STRING
DIM SHARED IDESettings_CustomFontSize AS LONG

FUNCTION __IDESettings_ToBool%% (BYVAL text AS STRING, BYVAL defaultValue AS _BYTE)
    DIM upperText AS STRING

    upperText = UCASE$(_TRIM$(text))
    IF upperText = "TRUE" OR upperText = "1" OR upperText = "YES" OR upperText = "ON" THEN
        __IDESettings_ToBool = _TRUE
    ELSEIF upperText = "FALSE" OR upperText = "0" OR upperText = "NO" OR upperText = "OFF" THEN
        __IDESettings_ToBool = _FALSE
    ELSE
        __IDESettings_ToBool = defaultValue
    END IF
END FUNCTION

FUNCTION __IDESettings_ReadBool%% (BYVAL section AS STRING, BYVAL cfgKey AS STRING, BYVAL defaultValue AS _BYTE)
    DIM rawValue AS STRING
    IF IDEConfig_Read(section, cfgKey, rawValue) THEN
        __IDESettings_ReadBool = __IDESettings_ToBool(rawValue, defaultValue)
    ELSE
        __IDESettings_ReadBool = defaultValue
    END IF
END FUNCTION

FUNCTION __IDESettings_ReadLong& (BYVAL section AS STRING, BYVAL cfgKey AS STRING, BYVAL defaultValue AS LONG)
    DIM rawValue AS STRING
    IF IDEConfig_Read(section, cfgKey, rawValue) THEN
        __IDESettings_ReadLong = VAL(_TRIM$(rawValue))
    ELSE
        __IDESettings_ReadLong = defaultValue
    END IF
END FUNCTION

SUB IDESettings_SetDefaults
    IDESettings_IdeWidth = 120
    IDESettings_IdeHeight = 40
    IDESettings_IdeTopPosition = 0
    IDESettings_IdeLeftPosition = 0
    IDESettings_AutoPosition = _TRUE
    IDESettings_UseGuiDialogs = _TRUE
    IDESettings_UseFont8 = _FALSE
    IDESettings_CustomFont = _FALSE
    IDESettings_CustomFontFile = ""
    IDESettings_CustomFontSize = 16
END SUB

SUB IDESettings_LoadConfig
    IDESettings_IdeWidth = __IDESettings_ReadLong("IDE WINDOW 1", "IDE_Width", IDESettings_IdeWidth)
    IDESettings_IdeHeight = __IDESettings_ReadLong("IDE WINDOW 1", "IDE_Height", IDESettings_IdeHeight)
    IDESettings_IdeTopPosition = __IDESettings_ReadLong("IDE WINDOW 1", "IDE_TopPosition", IDESettings_IdeTopPosition)
    IDESettings_IdeLeftPosition = __IDESettings_ReadLong("IDE WINDOW 1", "IDE_LeftPosition", IDESettings_IdeLeftPosition)

    IDESettings_AutoPosition = __IDESettings_ReadBool("IDE DISPLAY SETTINGS", "IDE_AutoPosition", IDESettings_AutoPosition)
    IDESettings_UseFont8 = __IDESettings_ReadBool("IDE DISPLAY SETTINGS", "IDE_UseFont8", IDESettings_UseFont8)
    IDESettings_CustomFont = __IDESettings_ReadBool("IDE DISPLAY SETTINGS", "IDE_CustomFont", IDESettings_CustomFont)
    IDESettings_CustomFontSize = __IDESettings_ReadLong("IDE DISPLAY SETTINGS", "IDE_CustomFontSize", IDESettings_CustomFontSize)

    DIM rawCustomFont AS STRING
    IF IDEConfig_Read("IDE DISPLAY SETTINGS", "IDE_CustomFont$", rawCustomFont) THEN
        IDESettings_CustomFontFile = _TRIM$(rawCustomFont)
    END IF

    IDESettings_UseGuiDialogs = __IDESettings_ReadBool("GENERAL SETTINGS", "UseGuiDialogs", IDESettings_UseGuiDialogs)

    IF IDESettings_IdeWidth < 80 THEN IDESettings_IdeWidth = 80
    IF IDESettings_IdeHeight < 25 THEN IDESettings_IdeHeight = 25
    IF IDESettings_CustomFontSize < 8 THEN IDESettings_CustomFontSize = 8
END SUB

SUB IDESettings_SaveConfig (BYVAL windowWidth AS LONG, BYVAL windowHeight AS LONG, BYVAL leftPosition AS LONG, BYVAL topPosition AS LONG)
    IF windowWidth < 80 THEN windowWidth = 80
    IF windowHeight < 25 THEN windowHeight = 25

    IDEConfig_Write "IDE WINDOW 1", "IDE_Width", _TOSTR$(windowWidth)
    IDEConfig_Write "IDE WINDOW 1", "IDE_Height", _TOSTR$(windowHeight)
    IDEConfig_Write "IDE WINDOW 1", "IDE_LeftPosition", _TOSTR$(leftPosition)
    IDEConfig_Write "IDE WINDOW 1", "IDE_TopPosition", _TOSTR$(topPosition)

    IDEConfig_Write "IDE DISPLAY SETTINGS", "IDE_AutoPosition", _IIF(IDESettings_AutoPosition, "True", "False")
    IDEConfig_Write "IDE DISPLAY SETTINGS", "IDE_UseFont8", _IIF(IDESettings_UseFont8, "True", "False")
    IDEConfig_Write "IDE DISPLAY SETTINGS", "IDE_CustomFont", _IIF(IDESettings_CustomFont, "True", "False")
    IDEConfig_Write "IDE DISPLAY SETTINGS", "IDE_CustomFont$", IDESettings_CustomFontFile
    IDEConfig_Write "IDE DISPLAY SETTINGS", "IDE_CustomFontSize", _TOSTR$(IDESettings_CustomFontSize)

    IDEConfig_Write "GENERAL SETTINGS", "UseGuiDialogs", _IIF(IDESettings_UseGuiDialogs, "True", "False")
END SUB

FUNCTION IDESettings_PathSep$ ()
    IF INSTR(_OS$, "WIN") > 0 THEN
        IDESettings_PathSep = "\"
    ELSE
        IDESettings_PathSep = "/"
    END IF
END FUNCTION

FUNCTION IDESettings_FilePath$ (BYVAL fileName AS STRING)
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

    IDEConfig_SetFile IDESettings_FilePath("config.ini")
    IDESettings_SetDefaults
    IDESettings_LoadConfig
END SUB

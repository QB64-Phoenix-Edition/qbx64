$INCLUDEONCE

$CONSOLE

' Log levels
CONST LOGGER_LEVEL_TRACE = _LOG_TRACE
CONST LOGGER_LEVEL_INFO = _LOG_INFO
CONST LOGGER_LEVEL_WARNING = _LOG_WARN
CONST LOGGER_LEVEL_ERROR = _LOG_ERROR
CONST LOGGER_LEVEL_NONE = _LOG_NONE

DIM SHARED __Logger_Level AS _BYTE
__Logger_Level = LOGGER_LEVEL_INFO

SUB Logger_SetLevel (level AS _BYTE)
    __Logger_Level = level
END SUB

SUB Logger_Log (level AS _BYTE, message AS STRING)
    IF level >= __Logger_Level THEN
        DIM prefix AS STRING
        SELECT CASE level
            CASE LOGGER_LEVEL_TRACE: prefix = "[TRACE] "
            CASE LOGGER_LEVEL_INFO: prefix = "[INFO] "
            CASE LOGGER_LEVEL_WARNING: prefix = "[WARNING] "
            CASE LOGGER_LEVEL_ERROR: prefix = "[ERROR] "
        END SELECT

        _ECHO prefix + message
    END IF
END SUB

SUB Logger_Trace (message AS STRING)
    Logger_Log LOGGER_LEVEL_TRACE, message
END SUB

SUB Logger_Info (message AS STRING)
    Logger_Log LOGGER_LEVEL_INFO, message
END SUB

SUB Logger_Warning (message AS STRING)
    Logger_Log LOGGER_LEVEL_WARNING, message
END SUB

SUB Logger_Error (message AS STRING)
    Logger_Log LOGGER_LEVEL_ERROR, message
END SUB

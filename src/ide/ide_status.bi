$INCLUDEONCE

DIM SHARED Compiler_HasFatalError AS _BYTE
DIM SHARED Compiler_ExitCode AS LONG
DIM SHARED Compiler_LastErrorMessage AS STRING

SUB Compiler_ClearStatus
    Compiler_HasFatalError = _FALSE
    Compiler_ExitCode = 0
    Compiler_LastErrorMessage = ""
END SUB

SUB Compiler_RequestAbort (BYVAL message AS STRING)
    Compiler_HasFatalError = _TRUE
    Compiler_ExitCode = 1
    Compiler_LastErrorMessage = message
END SUB

FUNCTION Compiler_DidAbort%% ()
    Compiler_DidAbort = Compiler_HasFatalError
END FUNCTION

FUNCTION Compiler_GetExitCode& ()
    Compiler_GetExitCode = Compiler_ExitCode
END FUNCTION

FUNCTION Compiler_GetLastError$ ()
    Compiler_GetLastError = Compiler_LastErrorMessage
END FUNCTION

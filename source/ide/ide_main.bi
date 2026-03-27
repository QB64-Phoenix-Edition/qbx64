$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_help.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_render.bi'
'$INCLUDE:'ide_input.bi'

SUB IDE_Start (initialFile AS STRING)
    CALL Tui_Init(120, 40)
    CALL IDEState_Init
    CALL IDEBuffer_Init(initialFile)

    IDEState_CompilerExe = IDEBack_FindExe
    CALL IDEState_ClearDiag
    CALL IDEState_AddDiag(IDESTATE_DIAG_INFO, 0, "IDE ready")
    CALL IDEState_AddDiag(IDESTATE_DIAG_INFO, 0, "Compiler backend: " + IDEState_CompilerExe)
    CALL IDEState_AddHelpLine("Press F1 on a keyword for local language help.")
    CALL IDEState_AddHelpLine("Use F3 for syntax checks, F4 for lint, F5 for format.")
    CALL IDEState_AddHelpLine("F9 marks breakpoints and F10 records watches in the debug pane.")
    CALL IDEState_SetStatus("Loaded " + IDEBuffer_FileName)

    DO WHILE IDEState_ShouldQuit = _FALSE
        IF IDEState_NeedsDraw THEN CALL IDERender_Draw
        CALL IDEInput_Handle
        _LIMIT 30
    LOOP

    COLOR 7, 0
    CLS
    LOCATE 1, 1, 1
END SUB

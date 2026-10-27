$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_help.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_menu.bi'
'$INCLUDE:'ide_render.bi'
'$INCLUDE:'ide_input.bi'

SUB __IDE_MainHandleResize
    DIM newW AS LONG
    DIM newH AS LONG

    IF _RESIZE = 0 THEN EXIT SUB

    newW = _RESIZEWIDTH \ _FONTWIDTH
    newH = _RESIZEHEIGHT \ _FONTHEIGHT

    IF newW < 80 THEN newW = 80
    IF newH < 25 THEN newH = 25

    IF newW <> IDEState_ScreenW _ORELSE newH <> IDEState_ScreenH THEN
        Tui_Resize newW, newH
        IDEState_ScreenW = newW
        IDEState_ScreenH = newH
        IDEState_ActiveMenu = 0
        IDEState_MenuSelItem = 0
        IDEState_UpdateLayout
        IDEMenu_Init
        IDEMenu_RefreshFileMenu
        IDEState_SetStatus "Window resized to " + _TOSTR$(newW) + "x" + _TOSTR$(newH)
        IDEState_RequestDraw
    END IF

    DO WHILE _RESIZE
    LOOP
END SUB

SUB IDE_Start (BYVAL initialFile AS STRING)
    DIM configWidth AS LONG
    DIM configHeight AS LONG

    IDESettings_Init
    configWidth = IDESettings_IdeWidth
    configHeight = IDESettings_IdeHeight
    _ICON
    Tui_Init IDESettings_IdeWidth, IDESettings_IdeHeight

    IF IDESettings_CustomFont THEN
        Tui_SetConsoleFont IDESettings_CustomFontFile
        IF IDESettings_CustomFontSize > 0 THEN Tui_SetFontHeight IDESettings_CustomFontSize
    ELSEIF IDESettings_UseFont8 THEN
        Tui_SetFontHeight 8
    ELSE
        Tui_SetFontHeight 16
    END IF

    Tui_Resize configWidth, configHeight

    ' Drop stale startup resize events so they don't overwrite loaded config size.
    DO WHILE _RESIZE
    LOOP

    IF IDESettings_AutoPosition = _FALSE THEN
        _SCREENMOVE IDESettings_IdeLeftPosition, IDESettings_IdeTopPosition
    END IF

    IDEState_Init
    IDEMenu_Init
    IDEBuffer_Init initialFile
    IF CLI_SourceFilesCount > 1 THEN
        DIM cliIdx AS LONG
        FOR cliIdx = 2 TO CLI_SourceFilesCount
            IF LEN(CLI_SourceFiles(cliIdx)) > 0 THEN
                DIM cliSlot AS LONG
                cliSlot = IDEDoc_Open(CLI_SourceFiles(cliIdx))
            END IF
        NEXT
        IDEDoc_Tile
        IDEDoc_Activate 1
    END IF

    IDEState_CompilerExe = IDEBack_FindExe
    IDEState_LoadRecent
    IDEMenu_RefreshFileMenu
    IDEState_ClearDiag
    IDEState_AddDiag IDESTATE_DIAG_INFO, 0, "IDE ready"
    IDEState_AddDiag IDESTATE_DIAG_INFO, 0, "Compiler backend: " + IDEState_CompilerExe
    IDEState_AddHelpLine "Press F1 on a keyword for local language help."
    IDEState_AddHelpLine "Use F3 for syntax checks, F4 for lint, F5 to run, F6 for format."
    IDEState_AddHelpLine "F9 marks breakpoints and F10 records watches in the debug pane."
    IDEState_SetStatus "Loaded " + IDEBuffer_FileName + " | Config size " + _TOSTR$(configWidth) + "x" + _TOSTR$(configHeight) + " | Applied " + _TOSTR$(IDEState_ScreenW) + "x" + _TOSTR$(IDEState_ScreenH)

    DO WHILE IDEState_ShouldQuit = _FALSE
        IF _EXIT THEN
            __IDEInput_ConfirmQuit
        END IF
        __IDE_MainHandleResize
        IF IDEState_NeedsDraw THEN IDERender_Draw
        IDEInput_Handle
        Tui_Present
        _LIMIT 30
    LOOP

    IDESettings_SaveConfig IDEState_ScreenW, IDEState_ScreenH, _SCREENX, _SCREENY

    COLOR 7, 0
    CLS
    LOCATE 1, 1, 1
END SUB

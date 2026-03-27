$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_help.bi'

FUNCTION __IDEInput_PaneMax& ()
    DIM itemCount AS LONG
    DIM viewH AS LONG
    DIM result AS LONG

    IF IDEState_PaneVisible = _FALSE THEN
        __IDEInput_PaneMax = 1
        EXIT FUNCTION
    END IF

    SELECT CASE IDEState_PaneMode
        CASE IDESTATE_PANE_DIAG
            itemCount = IDEState_DiagCount
        CASE IDESTATE_PANE_HELP
            itemCount = IDEState_HelpCount
        CASE ELSE
            itemCount = 5 + IDEState_BreakCount + IDEState_WatchCount
    END SELECT

    viewH = _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
    result = itemCount - viewH + 1
    IF result < 1 THEN result = 1
    __IDEInput_PaneMax = result
END FUNCTION

SUB __IDEInput_Save
    DIM pathText AS STRING

    IF LEN(IDEBuffer_FilePath) = 0 THEN
        pathText = Tui_Prompt$("Save File", "Enter output path", "untitled.bas")
        IF Tui_PromptCancelled THEN EXIT SUB
        pathText = _TRIM$(pathText)
        IF LEN(pathText) = 0 THEN EXIT SUB
        IDEBuffer_FilePath = pathText
        IDEBuffer_FileName = __IDEBuffer_BaseName(pathText)
    END IF

    IF IDEBuffer_Save THEN
        IDEState_SetStatus "Saved " + IDEBuffer_FilePath
    ELSE
        IDEState_SetStatus "Save failed"
    END IF
END SUB

SUB __IDEInput_ToggleFocus
    IF IDEState_PaneVisible = _FALSE THEN
        IDEState_ShowPaneMode IDEState_PaneMode
        IDEState_Focus = IDESTATE_FOCUS_PANE
    ELSEIF IDEState_Focus = IDESTATE_FOCUS_EDITOR THEN
        IDEState_Focus = IDESTATE_FOCUS_PANE
    ELSE
        IDEState_Focus = IDESTATE_FOCUS_EDITOR
    END IF
    IDEState_RequestDraw
END SUB

SUB __IDEInput_ConfirmQuit
    IF IDEBuffer_Dirty THEN
        IF Tui_Confirm("Unsaved Changes", "Discard changes and quit?") = 0 THEN EXIT SUB
    END IF
    IDEState_ShouldQuit = _TRUE
END SUB

SUB __IDEInput_HandlePaneKey (keyCode AS LONG)
    DIM maxPos AS LONG

    maxPos = __IDEInput_PaneMax

    SELECT CASE keyCode
        CASE _KEY_UP
            IF IDEState_PaneScroll > 1 THEN IDEState_PaneScroll = IDEState_PaneScroll - 1
        CASE _KEY_DOWN
            IF IDEState_PaneScroll < maxPos THEN IDEState_PaneScroll = IDEState_PaneScroll + 1
        CASE _KEY_PAGEUP
            IDEState_PaneScroll = IDEState_PaneScroll - _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
            IF IDEState_PaneScroll < 1 THEN IDEState_PaneScroll = 1
        CASE _KEY_PAGEDOWN
            IDEState_PaneScroll = IDEState_PaneScroll + _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
            IF IDEState_PaneScroll > maxPos THEN IDEState_PaneScroll = maxPos
        CASE _KEY_HOME
            IDEState_PaneScroll = 1
        CASE _KEY_END
            IDEState_PaneScroll = maxPos
    END SELECT

    IDEState_RequestDraw
END SUB

SUB __IDEInput_HandleEditKey (keyCode AS LONG)
    DIM insertText AS STRING

    SELECT CASE keyCode
        CASE _KEY_LEFT
            IDEBuffer_MoveLeft
        CASE _KEY_RIGHT
            IDEBuffer_MoveRight
        CASE _KEY_UP
            IDEBuffer_MoveUp
        CASE _KEY_DOWN
            IDEBuffer_MoveDown
        CASE _KEY_HOME
            IDEBuffer_MoveHome
        CASE _KEY_END
            IDEBuffer_MoveEnd
        CASE _KEY_PAGEUP
            IDEBuffer_PageUp _CLAMP(IDEState_EditRect.h - 2, 1, 999999)
        CASE _KEY_PAGEDOWN
            IDEBuffer_PageDown _CLAMP(IDEState_EditRect.h - 2, 1, 999999)
        CASE _KEY_INSERT
            IDEBuffer_InsertMode = NOT IDEBuffer_InsertMode
            IF IDEBuffer_InsertMode THEN
                IDEState_SetStatus "Insert mode"
            ELSE
                IDEState_SetStatus "Overwrite mode"
            END IF
        CASE _KEY_DELETE
            IDEBuffer_DeleteChar
        CASE 8
            IDEBuffer_Backspace
        CASE 9
            insertText = SPACE$(4)
            IDEBuffer_InsertText insertText
        CASE 13
            IDEBuffer_InsertLine
        CASE ELSE
            IF keyCode >= 32 AND keyCode <= 126 THEN
                insertText = CHR$(keyCode)
                IDEBuffer_InsertText insertText
            END IF
    END SELECT

    IDEState_RequestDraw
END SUB

SUB IDEInput_Handle
    DIM keyCode AS LONG
    DIM wordText AS STRING

    keyCode = _KEYHIT
    IF keyCode = 0 THEN EXIT SUB

    SELECT CASE keyCode
        CASE 27
            IF IDEState_PaneVisible THEN
                IDEState_HidePane
                IDEState_SetStatus "Subwindow closed"
            ELSE
                __IDEInput_ConfirmQuit
                IDEState_RequestDraw
            END IF
            EXIT SUB
        CASE _KEY_F1
            IDEHelp_ShowCurrent
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F2
            IDEState_CyclePane
            EXIT SUB
        CASE _KEY_F3
            IDEBack_CheckSyntax
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F4
            IDEBack_RunLint
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F5
            IDEBack_Format
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F6
            IDEBack_RunProgram
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F7
            __IDEInput_Save
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F8
            __IDEInput_ToggleFocus
            EXIT SUB
        CASE _KEY_F9
            IDEState_ToggleBreak IDEBuffer_CurLine
            IDEBack_ShowDebug
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F10
            wordText = IDEBuffer_CurrentWord
            IF LEN(wordText) > 0 THEN
                IDEState_AddWatch wordText
                IDEBack_ShowDebug
            ELSE
                IDEState_SetStatus "No symbol under cursor to watch"
            END IF
            IDEState_RequestDraw
            EXIT SUB
        CASE 9
            __IDEInput_ToggleFocus
            EXIT SUB
    END SELECT

    IF IDEState_Focus = IDESTATE_FOCUS_PANE THEN
        __IDEInput_HandlePaneKey keyCode
    ELSE
        __IDEInput_HandleEditKey keyCode
    END IF
END SUB

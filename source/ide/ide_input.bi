$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_help.bi'

FUNCTION __IDEInput_PaneMax& ()
    SELECT CASE IDEState_PaneMode
        CASE IDESTATE_PANE_DIAG
            __IDEInput_PaneMax = IDEState_DiagCount
        CASE IDESTATE_PANE_HELP
            __IDEInput_PaneMax = IDEState_HelpCount
        CASE ELSE
            __IDEInput_PaneMax = 6 + IDEState_BreakCount + IDEState_WatchCount
    END SELECT

    IF __IDEInput_PaneMax < 1 THEN __IDEInput_PaneMax = 1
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
            CALL IDEState_SetStatus("Saved " + IDEBuffer_FilePath)
    ELSE
        CALL IDEState_SetStatus("Save failed")
    END IF
END SUB

SUB __IDEInput_ToggleFocus
    IF IDEState_Focus = IDESTATE_FOCUS_EDITOR THEN
        IDEState_Focus = IDESTATE_FOCUS_PANE
    ELSE
        IDEState_Focus = IDESTATE_FOCUS_EDITOR
    END IF
    CALL IDEState_RequestDraw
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
            IDEState_PaneScroll = IDEState_PaneScroll - (IDEState_PaneRect.h - 3)
            IF IDEState_PaneScroll < 1 THEN IDEState_PaneScroll = 1
        CASE _KEY_PAGEDOWN
            IDEState_PaneScroll = IDEState_PaneScroll + (IDEState_PaneRect.h - 3)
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
            CALL IDEBuffer_PageUp(IDEState_EditRect.h - 3)
        CASE _KEY_PAGEDOWN
            CALL IDEBuffer_PageDown(IDEState_EditRect.h - 3)
        CASE _KEY_INSERT
            IDEBuffer_InsertMode = NOT IDEBuffer_InsertMode
            IF IDEBuffer_InsertMode THEN
                CALL IDEState_SetStatus("Insert mode")
            ELSE
                CALL IDEState_SetStatus("Overwrite mode")
            END IF
        CASE _KEY_DELETE
            CALL IDEBuffer_DeleteChar
        CASE 8
            CALL IDEBuffer_Backspace
        CASE 9
            insertText = SPACE$(4)
            CALL IDEBuffer_InsertText(insertText)
        CASE 13
            CALL IDEBuffer_InsertLine
        CASE ELSE
            IF keyCode >= 32 AND keyCode <= 126 THEN
                insertText = CHR$(keyCode)
                CALL IDEBuffer_InsertText(insertText)
            END IF
    END SELECT

    CALL IDEState_RequestDraw
END SUB

SUB IDEInput_Handle
    DIM keyCode AS LONG
    DIM wordText AS STRING

    keyCode = _KEYHIT
    IF keyCode = 0 THEN EXIT SUB

    SELECT CASE keyCode
        CASE 27
            CALL __IDEInput_ConfirmQuit
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F1
            CALL IDEHelp_ShowCurrent
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F2
            CALL IDEState_CyclePane
            EXIT SUB
        CASE _KEY_F3
            CALL IDEBack_CheckSyntax
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F4
            CALL IDEBack_RunLint
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F5
            CALL IDEBack_Format
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F6
            CALL IDEBack_RunProgram
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F7
            CALL __IDEInput_Save
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F8
            CALL __IDEInput_ToggleFocus
            EXIT SUB
        CASE _KEY_F9
            CALL IDEState_ToggleBreak(IDEBuffer_CurLine)
            CALL IDEBack_ShowDebug
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F10
            wordText = IDEBuffer_CurrentWord
            IF LEN(wordText) > 0 THEN
                CALL IDEState_AddWatch(wordText)
                CALL IDEBack_ShowDebug
            ELSE
                CALL IDEState_SetStatus("No symbol under cursor to watch")
            END IF
            CALL IDEState_RequestDraw
            EXIT SUB
        CASE 9
            CALL __IDEInput_ToggleFocus
            EXIT SUB
    END SELECT

    IF IDEState_Focus = IDESTATE_FOCUS_PANE THEN
        CALL __IDEInput_HandlePaneKey(keyCode)
    ELSE
        CALL __IDEInput_HandleEditKey(keyCode)
    END IF
END SUB

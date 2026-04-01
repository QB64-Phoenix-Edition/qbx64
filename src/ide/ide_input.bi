$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_help.bi'

DIM SHARED __IDEInput_MouseBtnDown AS _BYTE
DIM SHARED __IDEInput_PendingMenuAction AS LONG
DIM SHARED __IDEInput_PendingMenuIdx AS LONG
DIM SHARED __IDEInput_PendingMenuItem AS LONG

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
    DIM saveDialogResult AS STRING

    IF LEN(IDEBuffer_FilePath) = 0 THEN
        saveDialogResult = _SAVEFILEDIALOG$("Save Source File", "untitled.bas", "*.bas|*.BAS|*.Bas|*.bi|*.BI|*.Bi|*.bm|*.BM|*.Bm", "QB Source Files")
        pathText = _TRIM$(saveDialogResult)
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
    DIM confirmResult AS LONG

    IF IDEBuffer_Dirty THEN
        confirmResult = _MESSAGEBOX("Unsaved Changes", "Discard changes and quit?", "yesno", "warning")
        IF confirmResult <> 1 THEN EXIT SUB
    END IF
    IDEState_ShouldQuit = _TRUE
END SUB

FUNCTION __IDEInput_GutterW& ()
    DIM digits AS LONG
    digits = LEN(_TOSTR$(IDEBuffer_LineCount))
    IF digits < 4 THEN digits = 4
    __IDEInput_GutterW = digits + 2
END FUNCTION

SUB __IDEInput_ClickEditor (mouseCol AS LONG, mouseRow AS LONG)
    DIM gutterW AS LONG
    DIM contentX AS LONG
    DIM contentYStart AS LONG
    DIM contentYEnd AS LONG
    DIM clickedLine AS LONG
    DIM clickedCol AS LONG

    gutterW = __IDEInput_GutterW
    contentX = IDEState_EditRect.x + gutterW + 2
    contentYStart = IDEState_EditRect.y + 1
    contentYEnd = IDEState_EditRect.y + IDEState_EditRect.h - 2

    IF mouseRow < contentYStart OR mouseRow > contentYEnd THEN EXIT SUB
    IF mouseCol < contentX THEN EXIT SUB

    clickedLine = IDEBuffer_ScrollLine + (mouseRow - contentYStart)
    clickedCol = IDEBuffer_ScrollCol + (mouseCol - contentX)

    IF clickedLine < 1 THEN clickedLine = 1
    IF clickedLine > IDEBuffer_LineCount THEN clickedLine = IDEBuffer_LineCount
    IF clickedCol < 1 THEN clickedCol = 1

    IDEBuffer_CurLine = clickedLine
    IDEBuffer_CurCol = _CLAMP(clickedCol, 1, LEN(IDEBuffer_Lines(IDEBuffer_CurLine)) + 1)
    IDEBuffer_PrefCol = IDEBuffer_CurCol
    IDEState_Focus = IDESTATE_FOCUS_EDITOR
    IDEState_RequestDraw
END SUB

SUB __IDEMenu_NavSkipSep (menuIdx AS LONG, direction AS LONG)
    DIM n AS LONG
    DIM nextIdx AS LONG
    DIM tries AS LONG

    n = __IDEMenu_ItemCnt(menuIdx)
    nextIdx = IDEState_MenuSelItem + direction
    tries = 0

    DO
        IF nextIdx < 1 THEN nextIdx = n
        IF nextIdx > n THEN nextIdx = 1
        tries = tries + 1
        IF tries > n THEN EXIT DO
        IF __IDEMenu_ITitle(menuIdx, nextIdx) <> "---" THEN
            IDEState_MenuSelItem = nextIdx
            IDEState_RequestDraw
            EXIT DO
        END IF
        nextIdx = nextIdx + direction
    LOOP
END SUB

SUB __IDEMenu_SelectFirst (menuIdx AS LONG)
    DIM i AS LONG
    DIM n AS LONG

    IDEState_MenuSelItem = 0
    n = __IDEMenu_ItemCnt(menuIdx)
    FOR i = 1 TO n
        IF __IDEMenu_ITitle(menuIdx, i) <> "---" THEN
            IDEState_MenuSelItem = i
            EXIT FOR
        END IF
    NEXT
END SUB

SUB __IDEInput_ClearPendingMenuAction
    __IDEInput_PendingMenuAction = 0
    __IDEInput_PendingMenuIdx = 0
    __IDEInput_PendingMenuItem = 0
END SUB

SUB __IDEInput_RunMenuAction (actionId AS LONG)
    __IDEInput_ClearPendingMenuAction
    IDEState_ActiveMenu = 0
    IDEState_MenuSelItem = 0
    IDEState_RequestDraw

    ' Flush one frame so menu closes before opening blocking dialogs.
    IDERender_Draw
    Tui_Present

    IF actionId > 0 THEN IDEMenu_DispatchAction actionId
END SUB

SUB __IDEInput_HandleMouse
    DIM mouseCol AS LONG
    DIM mouseRow AS LONG
    DIM wheelDelta AS LONG
    DIM btnNow AS _BYTE
    DIM hitMenu AS LONG
    DIM hitItem AS LONG
    DIM actionId AS LONG
    DIM newSel AS LONG
    DIM paneTop AS LONG
    DIM paneBot AS LONG

    DO WHILE _MOUSEINPUT
        mouseCol = _MOUSEX
        mouseRow = _MOUSEY
        wheelDelta = _MOUSEWHEEL
        btnNow = _MOUSEBUTTON(1)

        ' Scroll wheel — only when no menu is open
        IF wheelDelta <> 0 AND IDEState_ActiveMenu = 0 THEN
            IF IDEState_Focus = IDESTATE_FOCUS_PANE AND IDEState_PaneVisible THEN
                IDEState_PaneScroll = _CLAMP(IDEState_PaneScroll + wheelDelta * 3, 1, __IDEInput_PaneMax)
            ELSE
                IDEBuffer_DetachedScroll = _TRUE
                IDEBuffer_ScrollLine = _CLAMP(IDEBuffer_ScrollLine + wheelDelta * 3, 1, IDEBuffer_LineCount)
            END IF
            IDEState_RequestDraw
        END IF

        ' Hover while menu is open:
        ' 1) Move across top menu bar to switch active dropdown.
        ' 2) Inside dropdown, update highlighted item.
        IF IDEState_ActiveMenu > 0 THEN
            IF mouseRow = 1 THEN
                hitMenu = IDEMenu_HitTestBar(mouseCol)
                IF hitMenu > 0 AND hitMenu <> IDEState_ActiveMenu THEN
                    IDEState_ActiveMenu = hitMenu
                    __IDEMenu_SelectFirst IDEState_ActiveMenu
                    IDEState_RequestDraw
                END IF
            ELSEIF mouseRow >= 3 THEN
                IF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) THEN
                    newSel = IDEMenu_HitTestDrop(IDEState_ActiveMenu, mouseRow)
                    IF newSel > 0 THEN
                        IF __IDEMenu_ITitle(IDEState_ActiveMenu, newSel) <> "---" THEN
                            IF newSel <> IDEState_MenuSelItem THEN
                                IDEState_MenuSelItem = newSel
                                IDEState_RequestDraw
                            END IF
                        END IF
                    END IF
                END IF
            END IF
        END IF

        ' Click
        IF btnNow AND (__IDEInput_MouseBtnDown = _FALSE) THEN
            IF IDEState_ActiveMenu > 0 THEN
                IF mouseRow = 1 THEN
                    __IDEInput_ClearPendingMenuAction
                    hitMenu = IDEMenu_HitTestBar(mouseCol)
                    IF hitMenu = IDEState_ActiveMenu OR hitMenu = 0 THEN
                        IDEState_ActiveMenu = 0
                        IDEState_MenuSelItem = 0
                    ELSE
                        IDEState_ActiveMenu = hitMenu
                        __IDEMenu_SelectFirst IDEState_ActiveMenu
                    END IF
                    IDEState_RequestDraw
                ELSEIF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) THEN
                    hitItem = IDEMenu_HitTestDrop(IDEState_ActiveMenu, mouseRow)
                    IF hitItem > 0 THEN
                        IF __IDEMenu_ITitle(IDEState_ActiveMenu, hitItem) <> "---" THEN
                            __IDEInput_PendingMenuAction = __IDEMenu_IAction(IDEState_ActiveMenu, hitItem)
                            __IDEInput_PendingMenuIdx = IDEState_ActiveMenu
                            __IDEInput_PendingMenuItem = hitItem
                            IDEState_MenuSelItem = hitItem
                            IDEState_RequestDraw
                        END IF
                    END IF
                ELSE
                    __IDEInput_ClearPendingMenuAction
                    IDEState_ActiveMenu = 0
                    IDEState_MenuSelItem = 0
                    IDEState_RequestDraw
                    ' Pass click through to editor/pane below
                    IF mouseRow >= IDEState_EditRect.y AND mouseRow < IDEState_EditRect.y + IDEState_EditRect.h THEN
                        __IDEInput_ClickEditor mouseCol, mouseRow
                    END IF
                END IF
            ELSE
                ' No menu open
                IF mouseRow = 1 THEN
                    __IDEInput_ClearPendingMenuAction
                    hitMenu = IDEMenu_HitTestBar(mouseCol)
                    IF hitMenu > 0 THEN
                        IDEState_ActiveMenu = hitMenu
                        __IDEMenu_SelectFirst IDEState_ActiveMenu
                        IDEState_RequestDraw
                    END IF
                ELSE
                    paneTop = IDEState_PaneRect.y
                    paneBot = IDEState_PaneRect.y + IDEState_PaneRect.h - 1
                    IF IDEState_PaneVisible AND mouseRow >= paneTop AND mouseRow <= paneBot THEN
                        IDEState_Focus = IDESTATE_FOCUS_PANE
                        IDEState_RequestDraw
                    ELSEIF mouseRow >= IDEState_EditRect.y AND mouseRow < IDEState_EditRect.y + IDEState_EditRect.h THEN
                        __IDEInput_ClickEditor mouseCol, mouseRow
                    END IF
                END IF
            END IF
        END IF

        ' Mouse-up commit for menu actions.
        IF (btnNow = _FALSE) AND __IDEInput_MouseBtnDown THEN
            IF __IDEInput_PendingMenuAction > 0 THEN
                actionId = 0

                IF IDEState_ActiveMenu = __IDEInput_PendingMenuIdx THEN
                    IF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) THEN
                        hitItem = IDEMenu_HitTestDrop(IDEState_ActiveMenu, mouseRow)
                        IF hitItem = __IDEInput_PendingMenuItem THEN
                            actionId = __IDEInput_PendingMenuAction
                        END IF
                    END IF
                END IF

                __IDEInput_ClearPendingMenuAction
                IF actionId > 0 THEN __IDEInput_RunMenuAction actionId
            END IF
        END IF

        __IDEInput_MouseBtnDown = btnNow
    LOOP
END SUB

SUB __IDEInput_HandleMenuKey (keyCode AS LONG)
    DIM actionId AS LONG

    SELECT CASE keyCode
        CASE _KEY_UP
            IF IDEState_MenuSelItem = 0 THEN IDEState_MenuSelItem = 1
            __IDEMenu_NavSkipSep IDEState_ActiveMenu, -1
        CASE _KEY_DOWN
            IF IDEState_MenuSelItem = 0 THEN
                IDEState_MenuSelItem = 0
                __IDEMenu_NavSkipSep IDEState_ActiveMenu, 1
            ELSE
                __IDEMenu_NavSkipSep IDEState_ActiveMenu, 1
            END IF
        CASE _KEY_LEFT
            IDEState_ActiveMenu = IDEState_ActiveMenu - 1
            IF IDEState_ActiveMenu < 1 THEN IDEState_ActiveMenu = IDEMENU_COUNT
            IDEState_MenuSelItem = 0
            IDEState_RequestDraw
        CASE _KEY_RIGHT
            IDEState_ActiveMenu = IDEState_ActiveMenu + 1
            IF IDEState_ActiveMenu > IDEMENU_COUNT THEN IDEState_ActiveMenu = 1
            IDEState_MenuSelItem = 0
            IDEState_RequestDraw
        CASE 13
            IF IDEState_MenuSelItem > 0 THEN
                actionId = __IDEMenu_IAction(IDEState_ActiveMenu, IDEState_MenuSelItem)
                __IDEInput_RunMenuAction actionId
            END IF
        CASE 27
            __IDEInput_ClearPendingMenuAction
            IDEState_ActiveMenu = 0
            IDEState_MenuSelItem = 0
            IDEState_RequestDraw
        CASE ELSE
            ' Ignore non-navigation keys while the menu is open.
            ' This prevents Alt+letter activation from immediately closing the menu.
    END SELECT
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
    DIM isCtrl AS _BYTE

    isCtrl = _KEYDOWN(_KEY_LCTRL) _ORELSE _KEYDOWN(_KEY_RCTRL)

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
            IF isCtrl THEN
                IDEBuffer_GotoLine 1
                IDEBuffer_MoveHome
            ELSE
                IDEBuffer_MoveHome
            END IF
        CASE _KEY_END
            IF isCtrl THEN
                IDEBuffer_GotoLine IDEBuffer_LineCount
                IDEBuffer_MoveEnd
            ELSE
                IDEBuffer_MoveEnd
            END IF
        CASE _KEY_PAGEUP
            IDEBuffer_PageUp _CLAMP(IDEState_EditRect.h - 2, 1, 999999)
        CASE _KEY_PAGEDOWN
            IDEBuffer_PageDown _CLAMP(IDEState_EditRect.h - 2, 1, 999999)
        CASE _KEY_INSERT
            IDEBuffer_InsertMode = NOT IDEBuffer_InsertMode
            IDEState_SetStatus _IIF(IDEBuffer_InsertMode, "Insert mode", "Overwrite mode")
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
    DIM altHeld AS _BYTE
    DIM menuIdx AS LONG
    DIM altLetter AS STRING

    __IDEInput_HandleMouse

    ' Sync Alt highlight state: redraw when Alt is pressed or released
    altHeld = _IIF(_KEYDOWN(_KEY_LALT) _ORELSE _KEYDOWN(_KEY_RALT), _TRUE, _FALSE)
    IF altHeld <> IDEState_AltHighlight THEN
        IDEState_AltHighlight = altHeld
        IDEState_RequestDraw
    END IF

    keyCode = _KEYHIT
    IF keyCode = 0 THEN EXIT SUB

    ' Skip raw Alt key-down/up events
    IF keyCode = _KEY_LALT _ORELSE keyCode = _KEY_RALT _ORELSE _
       keyCode = -_KEY_LALT _ORELSE keyCode = -_KEY_RALT THEN
        EXIT SUB
    END IF

    ' Alt+letter: open matching menu by accelerator (first letter of title)
    IF altHeld _ANDALSO IDEState_ActiveMenu = 0 _ANDALSO keyCode >= 32 _ANDALSO keyCode <= 126 THEN
        altLetter = UCASE$(CHR$(keyCode))
        FOR menuIdx = 1 TO IDEMENU_COUNT
            IF UCASE$(LEFT$(__IDEMenu_Title(menuIdx), 1)) = altLetter THEN
                IDEState_ActiveMenu = menuIdx
                __IDEMenu_SelectFirst IDEState_ActiveMenu
                IDEState_AltHighlight = _FALSE
                IDEState_RequestDraw
                EXIT SUB
            END IF
        NEXT
    END IF

    ' Menu open — route all keys to menu handler
    IF IDEState_ActiveMenu > 0 THEN
        __IDEInput_HandleMenuKey keyCode
        EXIT SUB
    END IF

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
        CASE 19
            __IDEInput_Save
            IDEState_RequestDraw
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

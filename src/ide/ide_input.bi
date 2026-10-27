$INCLUDEONCE

'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_help.bi'
'$INCLUDE:'ide_menu.bi'
'$INCLUDE:'ide_render.bi'

DIM SHARED __IDEInput_MouseBtnDown AS _BYTE
DIM SHARED __IDEInput_PendingMenuAction AS LONG
DIM SHARED __IDEInput_PendingMenuIdx AS LONG
DIM SHARED __IDEInput_PendingMenuItem AS LONG
DIM SHARED __IDEInput_PendingSubmenuId AS LONG
DIM SHARED __IDEInput_PendingSubmenuItem AS LONG
DIM SHARED __IDEInput_ScrollDragMode AS LONG
DIM SHARED __IDEInput_ScrollDragAnchorCell AS LONG
DIM SHARED __IDEInput_ScrollDragAnchorPos AS LONG
DIM SHARED __IDEInput_ScrollDragMax AS LONG
DIM SHARED __IDEInput_ScrollDragTrackSpan AS LONG
DIM SHARED __IDEInput_ScrollArrowMode AS LONG
DIM SHARED __IDEInput_ScrollArrowCol AS LONG
DIM SHARED __IDEInput_ScrollArrowRow AS LONG
DIM SHARED __IDEInput_ScrollArrowNextTime AS DOUBLE

CONST __IDEINPUT_SARROW_NONE = 0
CONST __IDEINPUT_SARROW_EDIT_V_UP = 1
CONST __IDEINPUT_SARROW_EDIT_V_DOWN = 2
CONST __IDEINPUT_SARROW_EDIT_H_LEFT = 3
CONST __IDEINPUT_SARROW_EDIT_H_RIGHT = 4
CONST __IDEINPUT_SARROW_PANE_V_UP = 5
CONST __IDEINPUT_SARROW_PANE_V_DOWN = 6
CONST __IDEINPUT_SARROW_INITIAL_DELAY = 0.4
CONST __IDEINPUT_SARROW_REPEAT_INTERVAL = 0.05

CONST __IDEINPUT_SCROLLDRAG_NONE = 0
CONST __IDEINPUT_SCROLLDRAG_EDITOR_V = 1
CONST __IDEINPUT_SCROLLDRAG_EDITOR_H = 2
CONST __IDEINPUT_SCROLLDRAG_PANE_V = 3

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
    IF digits < 1 THEN digits = 1
    __IDEInput_GutterW = digits + 2
END FUNCTION

FUNCTION __IDEInput_HitDocWindow& (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM bestSlot AS LONG
    DIM bestZ AS LONG
    DIM i AS LONG
    bestSlot = 0
    bestZ = -1

    FOR i = 1 TO IDEDOC_MAX
        IF IDEDocs(i).isOpen THEN
            DIM r AS Tui_Rect
            r = IDEDocs(i).rect
            IF IDEDocs(i).isMaximized THEN
                r.x = 1: r.y = 2: r.w = IDEState_ScreenW: r.h = IDEState_EditRect.h
            END IF
            IF Tui_RectContains(r, mouseCol, mouseRow) THEN
                IF IDEDocs(i).zOrder > bestZ THEN
                    bestZ = IDEDocs(i).zOrder
                    bestSlot = i
                END IF
            END IF
        END IF
    NEXT
    __IDEInput_HitDocWindow = bestSlot
END FUNCTION

SUB __IDEInput_ClickEditor (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM hitSlot AS LONG
    hitSlot = __IDEInput_HitDocWindow(mouseCol, mouseRow)
    IF hitSlot = 0 THEN EXIT SUB

    IF hitSlot <> IDEDoc_Active THEN
        IDEDoc_Activate hitSlot
    END IF

    DIM r AS Tui_Rect
    r = IDEDocs(hitSlot).rect
    IF IDEDocs(hitSlot).isMaximized THEN
        r.x = 1: r.y = 2: r.w = IDEState_ScreenW: r.h = IDEState_EditRect.h
    END IF

    ' 1. Check title bar clicks (row r.y)
    IF mouseRow = r.y THEN
        ' Close box [■] at r.x + 2 .. r.x + 4
        IF mouseCol >= r.x + 2 AND mouseCol <= r.x + 4 THEN
            IDEDoc_Close hitSlot
            EXIT SUB
        END IF

        ' Zoom box [↑] / [↕] at r.x + r.w - 5 .. r.x + r.w - 3
        IF mouseCol >= r.x + r.w - 5 AND mouseCol <= r.x + r.w - 3 THEN
            IDEDoc_ToggleZoom hitSlot
            EXIT SUB
        END IF

        ' Title drag
        IF NOT IDEDocs(hitSlot).isMaximized THEN
            IDEDoc_DragSlot = hitSlot
            IDEDoc_DragMode = 1
            IDEDoc_DragAnchorCol = mouseCol
            IDEDoc_DragAnchorRow = mouseRow
            IDEDoc_DragOrigRect = IDEDocs(hitSlot).rect
        END IF
        EXIT SUB
    END IF

    ' 2. Check resize corner (r.x + r.w - 1, r.y + r.h - 1)
    IF mouseRow = r.y + r.h - 1 AND mouseCol = r.x + r.w - 1 THEN
        IF NOT IDEDocs(hitSlot).isMaximized THEN
            IDEDoc_DragSlot = hitSlot
            IDEDoc_DragMode = 2
            IDEDoc_DragAnchorCol = mouseCol
            IDEDoc_DragAnchorRow = mouseRow
            IDEDoc_DragOrigRect = IDEDocs(hitSlot).rect
        END IF
        EXIT SUB
    END IF

    ' 3. Check vertical scrollbar on right border (col r.x + r.w - 1)
    IF mouseCol = r.x + r.w - 1 AND mouseRow > r.y AND mouseRow < r.y + r.h - 1 THEN
        IF mouseRow = r.y + 1 THEN
            IDEDocs(hitSlot).scrollLine = _CLAMP(IDEDocs(hitSlot).scrollLine - 1, 1, IDEDocs(hitSlot).lineCount)
        ELSEIF mouseRow = r.y + r.h - 2 THEN
            IDEDocs(hitSlot).scrollLine = _CLAMP(IDEDocs(hitSlot).scrollLine + 1, 1, IDEDocs(hitSlot).lineCount)
        ELSEIF mouseRow < r.y + ((r.h - 2) \ 2) THEN
            IDEDocs(hitSlot).scrollLine = _CLAMP(IDEDocs(hitSlot).scrollLine - (r.h - 4), 1, IDEDocs(hitSlot).lineCount)
        ELSE
            IDEDocs(hitSlot).scrollLine = _CLAMP(IDEDocs(hitSlot).scrollLine + (r.h - 4), 1, IDEDocs(hitSlot).lineCount)
        END IF
        IDEDocs(hitSlot).detachedScroll = _TRUE
        IDEDoc_SyncToBuffer hitSlot
        IDEState_RequestDraw
        EXIT SUB
    END IF

    ' 4. Check horizontal scrollbar on bottom border (row r.y + r.h - 1)
    IF mouseRow = r.y + r.h - 1 AND mouseCol > r.x AND mouseCol < r.x + r.w - 1 THEN
        IF mouseCol = r.x + 1 THEN
            IDEDocs(hitSlot).scrollCol = _CLAMP(IDEDocs(hitSlot).scrollCol - 4, 1, 80)
        ELSEIF mouseCol = r.x + r.w - 2 THEN
            IDEDocs(hitSlot).scrollCol = _CLAMP(IDEDocs(hitSlot).scrollCol + 4, 1, 80)
        END IF
        IDEDocs(hitSlot).detachedScroll = _TRUE
        IDEDoc_SyncToBuffer hitSlot
        IDEState_RequestDraw
        EXIT SUB
    END IF

    ' 5. Click in content area (code lines)
    DIM gutterDigits AS LONG, gutterW AS LONG, contentX AS LONG
    gutterDigits = LEN(_TOSTR$(IDEDocs(hitSlot).lineCount))
    IF gutterDigits < 1 THEN gutterDigits = 1
    gutterW = gutterDigits + 2
    contentX = r.x + 1 + gutterW + 1

    IF mouseCol >= contentX AND mouseCol < r.x + r.w - 1 AND mouseRow > r.y AND mouseRow < r.y + r.h - 1 THEN
        DIM clickedLine AS LONG, clickedCol AS LONG
        clickedLine = IDEDocs(hitSlot).scrollLine + (mouseRow - (r.y + 1))
        clickedCol = IDEDocs(hitSlot).scrollCol + (mouseCol - contentX)
        clickedLine = _CLAMP(clickedLine, 1, IDEDocs(hitSlot).lineCount)
        clickedCol = _CLAMP(clickedCol, 1, LEN(IDEDocs(hitSlot).lines(clickedLine)) + 1)

        IDEDocs(hitSlot).curLine = clickedLine
        IDEDocs(hitSlot).curCol = clickedCol
        IDEDocs(hitSlot).prefCol = clickedCol
        IDEDocs(hitSlot).selActive = _FALSE
        IDEDocs(hitSlot).selStartLine = clickedLine
        IDEDocs(hitSlot).selStartCol = clickedCol
        IDEDocs(hitSlot).selEndLine = clickedLine
        IDEDocs(hitSlot).selEndCol = clickedCol

        IDEDoc_DragSlot = hitSlot
        IDEDoc_DragMode = 3
        IDEDoc_SyncToBuffer hitSlot
        IDEState_Focus = IDESTATE_FOCUS_EDITOR
        IDEState_RequestDraw
    END IF
END SUB

SUB __IDEInput_UpdateDocDrag (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG, BYVAL btnNow AS _BYTE)
    IF IDEDoc_DragMode = 0 OR IDEDoc_DragSlot = 0 THEN EXIT SUB
    IF NOT IDEDocs(IDEDoc_DragSlot).isOpen THEN
        IDEDoc_DragMode = 0
        IDEDoc_DragSlot = 0
        EXIT SUB
    END IF

    IF btnNow = _FALSE THEN
        IDEDoc_DragMode = 0
        IDEDoc_DragSlot = 0
        EXIT SUB
    END IF

    SELECT CASE IDEDoc_DragMode
        CASE 1 ' Move window
            DIM newX AS LONG, newY AS LONG
            newX = IDEDoc_DragOrigRect.x + (mouseCol - IDEDoc_DragAnchorCol)
            newY = IDEDoc_DragOrigRect.y + (mouseRow - IDEDoc_DragAnchorRow)
            IF newX < 1 THEN newX = 1
            IF newY < 2 THEN newY = 2
            IF newX + IDEDoc_DragOrigRect.w - 1 > IDEState_ScreenW THEN newX = IDEState_ScreenW - IDEDoc_DragOrigRect.w + 1
            IF newY + IDEDoc_DragOrigRect.h - 1 > IDEState_EditRect.h + 1 THEN newY = IDEState_EditRect.h + 1 - IDEDoc_DragOrigRect.h + 1
            IDEDocs(IDEDoc_DragSlot).rect.x = newX
            IDEDocs(IDEDoc_DragSlot).rect.y = newY
            IDEDocs(IDEDoc_DragSlot).normalRect = IDEDocs(IDEDoc_DragSlot).rect
            IDEState_RequestDraw

        CASE 2 ' Resize window
            DIM newW AS LONG, newH AS LONG
            newW = IDEDoc_DragOrigRect.w + (mouseCol - IDEDoc_DragAnchorCol)
            newH = IDEDoc_DragOrigRect.h + (mouseRow - IDEDoc_DragAnchorRow)
            IF newW < 24 THEN newW = 24
            IF newH < 8 THEN newH = 8
            IF IDEDocs(IDEDoc_DragSlot).rect.x + newW - 1 > IDEState_ScreenW THEN newW = IDEState_ScreenW - IDEDocs(IDEDoc_DragSlot).rect.x + 1
            IF IDEDocs(IDEDoc_DragSlot).rect.y + newH - 1 > IDEState_EditRect.h + 1 THEN newH = IDEState_EditRect.h + 1 - IDEDocs(IDEDoc_DragSlot).rect.y + 1
            IDEDocs(IDEDoc_DragSlot).rect.w = newW
            IDEDocs(IDEDoc_DragSlot).rect.h = newH
            IDEDocs(IDEDoc_DragSlot).normalRect = IDEDocs(IDEDoc_DragSlot).rect
            IDEState_RequestDraw

        CASE 3 ' Text selection drag
            DIM slot AS LONG
            slot = IDEDoc_DragSlot
            DIM r AS Tui_Rect
            r = IDEDocs(slot).rect
            IF IDEDocs(slot).isMaximized THEN
                r.x = 1: r.y = 2: r.w = IDEState_ScreenW: r.h = IDEState_EditRect.h
            END IF
            DIM gutterDigits AS LONG, gutterW AS LONG, contentX AS LONG
            gutterDigits = LEN(_TOSTR$(IDEDocs(slot).lineCount))
            IF gutterDigits < 1 THEN gutterDigits = 1
            gutterW = gutterDigits + 2
            contentX = r.x + 1 + gutterW + 1

            DIM dragLine AS LONG, dragCol AS LONG
            dragLine = IDEDocs(slot).scrollLine + (mouseRow - (r.y + 1))
            dragCol = IDEDocs(slot).scrollCol + (mouseCol - contentX)
            dragLine = _CLAMP(dragLine, 1, IDEDocs(slot).lineCount)
            dragCol = _CLAMP(dragCol, 1, LEN(IDEDocs(slot).lines(dragLine)) + 1)

            IDEDocs(slot).curLine = dragLine
            IDEDocs(slot).curCol = dragCol
            IDEDocs(slot).prefCol = dragCol
            IDEDocs(slot).selEndLine = dragLine
            IDEDocs(slot).selEndCol = dragCol
            IF dragLine <> IDEDocs(slot).selStartLine OR dragCol <> IDEDocs(slot).selStartCol THEN
                IDEDocs(slot).selActive = _TRUE
            END IF
            IF slot = IDEDoc_Active THEN IDEDoc_SyncToBuffer slot
            IDEState_RequestDraw
    END SELECT
END SUB

SUB __IDEMenu_NavSkipSep (BYVAL menuIdx AS LONG, BYVAL direction AS LONG)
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
            IF IDEMenu_ItemSubmenu(menuIdx, IDEState_MenuSelItem) > 0 THEN
                IDEState_ActiveSubmenu = IDEMenu_ItemSubmenu(menuIdx, IDEState_MenuSelItem)
                IDEState_SubmenuParentItem = IDEState_MenuSelItem
                IDEState_SubmenuSelItem = 0
                __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
            ELSE
                IDEState_ActiveSubmenu = 0
                IDEState_SubmenuParentItem = 0
                IDEState_SubmenuSelItem = 0
            END IF
            IDEState_RequestDraw
            EXIT DO
        END IF
        nextIdx = nextIdx + direction
    LOOP
END SUB

SUB __IDEMenu_NavSkipSubSep (BYVAL submenuId AS LONG, BYVAL direction AS LONG)
    DIM n AS LONG
    DIM nextIdx AS LONG
    DIM tries AS LONG

    n = IDEMenu_SubItemCount(submenuId)
    IF n < 1 THEN EXIT SUB

    nextIdx = IDEState_SubmenuSelItem + direction
    tries = 0

    DO
        IF nextIdx < 1 THEN nextIdx = n
        IF nextIdx > n THEN nextIdx = 1
        tries = tries + 1
        IF tries > n THEN EXIT DO
        IF IDEMenu_SubItemTitle(submenuId, nextIdx) <> "---" THEN
            IDEState_SubmenuSelItem = nextIdx
            IDEState_RequestDraw
            EXIT DO
        END IF
        nextIdx = nextIdx + direction
    LOOP
END SUB

SUB __IDEMenu_SelectFirst (BYVAL menuIdx AS LONG)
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

    IF IDEState_MenuSelItem > 0 AND IDEMenu_ItemSubmenu(menuIdx, IDEState_MenuSelItem) > 0 THEN
        IDEState_ActiveSubmenu = IDEMenu_ItemSubmenu(menuIdx, IDEState_MenuSelItem)
        IDEState_SubmenuParentItem = IDEState_MenuSelItem
        IDEState_SubmenuSelItem = 0
        __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
    ELSE
        IDEState_ActiveSubmenu = 0
        IDEState_SubmenuParentItem = 0
        IDEState_SubmenuSelItem = 0
    END IF
END SUB

SUB __IDEInput_ClearPendingMenuAction
    __IDEInput_PendingMenuAction = 0
    __IDEInput_PendingMenuIdx = 0
    __IDEInput_PendingMenuItem = 0
    __IDEInput_PendingSubmenuId = 0
    __IDEInput_PendingSubmenuItem = 0
END SUB

SUB __IDEInput_RunMenuAction (BYVAL actionId AS LONG)
    __IDEInput_ClearPendingMenuAction
    IDEState_ActiveMenu = 0
    IDEState_MenuSelItem = 0
    IDEState_ActiveSubmenu = 0
    IDEState_SubmenuParentItem = 0
    IDEState_SubmenuSelItem = 0
    IDEState_RequestDraw

    ' Flush one frame so menu closes before opening blocking dialogs.
    IDERender_Draw
    Tui_Present

    IF actionId > 0 THEN IDEMenu_DispatchAction actionId
END SUB

FUNCTION __IDEInput_LongestLine& ()
    DIM i AS LONG
    DIM maxLen AS LONG
    DIM lineLen AS LONG

    maxLen = 0
    FOR i = 1 TO IDEBuffer_LineCount
        lineLen = LEN(IDEBuffer_ExpandTabs(IDEBuffer_Lines(i)))
        IF lineLen > maxLen THEN maxLen = lineLen
    NEXT

    __IDEInput_LongestLine = maxLen
END FUNCTION

FUNCTION __IDEInput_ScrollThumbPos& (BYVAL barStart AS LONG, BYVAL barLength AS LONG, BYVAL scrollPos AS LONG, BYVAL maxScroll AS LONG)
    DIM ratio AS SINGLE

    IF maxScroll < 1 THEN maxScroll = 1
    scrollPos = _CLAMP(scrollPos, 1, maxScroll)

    IF barLength <= 2 OR maxScroll = 1 THEN
        __IDEInput_ScrollThumbPos = barStart + _IIF(barLength > 2, 1, 0)
    ELSEIF scrollPos = 1 THEN
        __IDEInput_ScrollThumbPos = barStart + 1
    ELSEIF scrollPos = maxScroll THEN
        __IDEInput_ScrollThumbPos = barStart + barLength - 2
    ELSE
        ratio = (scrollPos - 1) / (maxScroll - 1)
        __IDEInput_ScrollThumbPos = barStart + 2 + INT(ratio * (barLength - 4))
    END IF
END FUNCTION

SUB __IDEInput_StopScrollThumbDrag
    __IDEInput_ScrollDragMode = __IDEINPUT_SCROLLDRAG_NONE
    __IDEInput_ScrollDragAnchorCell = 0
    __IDEInput_ScrollDragAnchorPos = 0
    __IDEInput_ScrollDragMax = 0
    __IDEInput_ScrollDragTrackSpan = 0
END SUB

FUNCTION __IDEInput_BeginScrollThumbDrag%% (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM scrollX AS LONG
    DIM scrollY AS LONG
    DIM scrollH AS LONG
    DIM scrollW AS LONG
    DIM thumbPos AS LONG
    DIM gutterW AS LONG
    DIM contentW AS LONG
    DIM barMax AS LONG
    DIM scrollMax AS LONG

    __IDEInput_BeginScrollThumbDrag = _FALSE

    ' Editor vertical thumb.
    scrollX = IDEState_EditRect.x + IDEState_EditRect.w - 1
    scrollY = IDEState_EditRect.y + 1
    scrollH = IDEState_EditRect.h - 2
    IF mouseCol = scrollX _ANDALSO mouseRow >= scrollY _ANDALSO mouseRow <= scrollY + scrollH - 1 THEN
        scrollMax = IDEBuffer_LineCount
        IF scrollMax < 1 THEN scrollMax = 1
        thumbPos = __IDEInput_ScrollThumbPos(scrollY, scrollH, IDEBuffer_ScrollLine, scrollMax)
        IF mouseRow = thumbPos THEN
            IDEState_Focus = IDESTATE_FOCUS_EDITOR
            __IDEInput_ScrollDragMode = __IDEINPUT_SCROLLDRAG_EDITOR_V
            __IDEInput_ScrollDragAnchorCell = mouseRow
            __IDEInput_ScrollDragAnchorPos = IDEBuffer_ScrollLine
            __IDEInput_ScrollDragMax = scrollMax
            __IDEInput_ScrollDragTrackSpan = scrollH - 3
            IDEBuffer_DetachedScroll = _TRUE
            __IDEInput_BeginScrollThumbDrag = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    ' Editor horizontal thumb.
    scrollY = IDEState_EditRect.y + IDEState_EditRect.h - 1
    scrollX = IDEState_EditRect.x + 1
    scrollW = IDEState_EditRect.w - 2
    IF mouseRow = scrollY _ANDALSO mouseCol >= scrollX _ANDALSO mouseCol <= scrollX + scrollW - 1 THEN
        gutterW = __IDEInput_GutterW
        contentW = IDEState_EditRect.w - gutterW - 3
        IF contentW < 1 THEN contentW = 1
        barMax = __IDEInput_LongestLine - contentW + 1
        IF barMax < 1 THEN barMax = 1

        thumbPos = __IDEInput_ScrollThumbPos(scrollX, scrollW, IDEBuffer_ScrollCol, barMax)
        IF mouseCol = thumbPos THEN
            IDEState_Focus = IDESTATE_FOCUS_EDITOR
            __IDEInput_ScrollDragMode = __IDEINPUT_SCROLLDRAG_EDITOR_H
            __IDEInput_ScrollDragAnchorCell = mouseCol
            __IDEInput_ScrollDragAnchorPos = IDEBuffer_ScrollCol
            __IDEInput_ScrollDragMax = barMax
            __IDEInput_ScrollDragTrackSpan = scrollW - 3
            IDEBuffer_DetachedScroll = _TRUE
            __IDEInput_BeginScrollThumbDrag = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    ' Pane vertical thumb.
    IF IDEState_PaneVisible AND IDEState_PaneRect.h >= 3 THEN
        scrollX = IDEState_PaneRect.x + IDEState_PaneRect.w - 1
        scrollY = IDEState_PaneRect.y + 1
        scrollH = IDEState_PaneRect.h - 2
        IF mouseCol = scrollX _ANDALSO mouseRow >= scrollY _ANDALSO mouseRow <= scrollY + scrollH - 1 THEN
            scrollMax = __IDEInput_PaneMax
            thumbPos = __IDEInput_ScrollThumbPos(scrollY, scrollH, IDEState_PaneScroll, scrollMax)
            IF mouseRow = thumbPos THEN
                IDEState_Focus = IDESTATE_FOCUS_PANE
                __IDEInput_ScrollDragMode = __IDEINPUT_SCROLLDRAG_PANE_V
                __IDEInput_ScrollDragAnchorCell = mouseRow
                __IDEInput_ScrollDragAnchorPos = IDEState_PaneScroll
                __IDEInput_ScrollDragMax = scrollMax
                __IDEInput_ScrollDragTrackSpan = scrollH - 3
                __IDEInput_BeginScrollThumbDrag = _TRUE
                EXIT FUNCTION
            END IF
        END IF
    END IF
END FUNCTION

FUNCTION __IDEInput_UpdateScrollThumbDrag%% (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG, BYVAL btnNow AS _BYTE)
    DIM deltaCells AS LONG
    DIM maxScroll AS LONG
    DIM newPos AS LONG
    DIM trackSpan AS LONG

    __IDEInput_UpdateScrollThumbDrag = _FALSE
    IF __IDEInput_ScrollDragMode = __IDEINPUT_SCROLLDRAG_NONE THEN EXIT FUNCTION

    IF btnNow = _FALSE THEN
        __IDEInput_StopScrollThumbDrag
        EXIT FUNCTION
    END IF

    SELECT CASE __IDEInput_ScrollDragMode
        CASE __IDEINPUT_SCROLLDRAG_EDITOR_V
            maxScroll = __IDEInput_ScrollDragMax
            IF maxScroll < 1 THEN maxScroll = 1
            trackSpan = __IDEInput_ScrollDragTrackSpan
            deltaCells = mouseRow - __IDEInput_ScrollDragAnchorCell
            IF trackSpan > 0 AND maxScroll > 1 THEN
                newPos = __IDEInput_ScrollDragAnchorPos + CINT((deltaCells * (maxScroll - 1)) / trackSpan)
            ELSE
                newPos = 1
            END IF
            newPos = _CLAMP(newPos, 1, maxScroll)
            IF newPos <> IDEBuffer_ScrollLine THEN
                IDEBuffer_ScrollLine = newPos
                IDEBuffer_DetachedScroll = _TRUE
                IDEState_RequestDraw
            END IF
            __IDEInput_UpdateScrollThumbDrag = _TRUE

        CASE __IDEINPUT_SCROLLDRAG_EDITOR_H
            maxScroll = __IDEInput_ScrollDragMax
            IF maxScroll < 1 THEN maxScroll = 1
            trackSpan = __IDEInput_ScrollDragTrackSpan
            deltaCells = mouseCol - __IDEInput_ScrollDragAnchorCell
            IF trackSpan > 0 AND maxScroll > 1 THEN
                newPos = __IDEInput_ScrollDragAnchorPos + CINT((deltaCells * (maxScroll - 1)) / trackSpan)
            ELSE
                newPos = 1
            END IF
            newPos = _CLAMP(newPos, 1, maxScroll)
            IF newPos <> IDEBuffer_ScrollCol THEN
                IDEBuffer_ScrollCol = newPos
                IDEBuffer_DetachedScroll = _TRUE
                IDEState_RequestDraw
            END IF
            __IDEInput_UpdateScrollThumbDrag = _TRUE

        CASE __IDEINPUT_SCROLLDRAG_PANE_V
            maxScroll = __IDEInput_ScrollDragMax
            IF maxScroll < 1 THEN maxScroll = 1
            trackSpan = __IDEInput_ScrollDragTrackSpan
            deltaCells = mouseRow - __IDEInput_ScrollDragAnchorCell
            IF trackSpan > 0 AND maxScroll > 1 THEN
                newPos = __IDEInput_ScrollDragAnchorPos + CINT((deltaCells * (maxScroll - 1)) / trackSpan)
            ELSE
                newPos = 1
            END IF
            newPos = _CLAMP(newPos, 1, maxScroll)
            IF newPos <> IDEState_PaneScroll THEN
                IDEState_PaneScroll = newPos
                IDEState_RequestDraw
            END IF
            __IDEInput_UpdateScrollThumbDrag = _TRUE
    END SELECT
END FUNCTION

FUNCTION __IDEInput_HandleScrollBarClick%% (BYVAL mouseCol AS LONG, BYVAL mouseRow AS LONG)
    DIM scrollX AS LONG
    DIM scrollY AS LONG
    DIM scrollH AS LONG
    DIM scrollW AS LONG
    DIM scrollMax AS LONG
    DIM thumbPos AS LONG
    DIM ratio AS SINGLE
    DIM pageStep AS LONG
    DIM gutterW AS LONG
    DIM contentW AS LONG
    DIM barMax AS LONG

    ' Editor vertical scrollbar.
    scrollX = IDEState_EditRect.x + IDEState_EditRect.w - 1
    scrollY = IDEState_EditRect.y + 1
    scrollH = IDEState_EditRect.h - 2
    IF mouseCol = scrollX _ANDALSO mouseRow >= scrollY _ANDALSO mouseRow <= scrollY + scrollH - 1 THEN
        IDEState_Focus = IDESTATE_FOCUS_EDITOR
        pageStep = _CLAMP(IDEState_EditRect.h - 2, 1, 999999)

        IF mouseRow = scrollY THEN
            IDEBuffer_ScrollLine = IDEBuffer_ScrollLine - 1
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_EDIT_V_UP
            __IDEInput_ScrollArrowCol = mouseCol
            __IDEInput_ScrollArrowRow = mouseRow
            __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
        ELSEIF mouseRow = scrollY + scrollH - 1 THEN
            IDEBuffer_ScrollLine = IDEBuffer_ScrollLine + 1
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_EDIT_V_DOWN
            __IDEInput_ScrollArrowCol = mouseCol
            __IDEInput_ScrollArrowRow = mouseRow
            __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
        ELSE
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE
            scrollMax = IDEBuffer_LineCount
            IF scrollMax < 1 THEN scrollMax = 1

            IF scrollH <= 2 OR scrollMax = 1 THEN
                thumbPos = scrollY + _IIF(scrollH > 2, 1, 0)
            ELSEIF IDEBuffer_ScrollLine = 1 THEN
                thumbPos = scrollY + 1
            ELSEIF IDEBuffer_ScrollLine = scrollMax THEN
                thumbPos = scrollY + scrollH - 2
            ELSE
                ratio = (IDEBuffer_ScrollLine - 1) / (scrollMax - 1)
                thumbPos = scrollY + 2 + INT(ratio * (scrollH - 4))
            END IF

            IF mouseRow < thumbPos THEN
                IDEBuffer_ScrollLine = IDEBuffer_ScrollLine - pageStep
            ELSEIF mouseRow > thumbPos THEN
                IDEBuffer_ScrollLine = IDEBuffer_ScrollLine + pageStep
            END IF
        END IF

        IDEBuffer_ScrollLine = _CLAMP(IDEBuffer_ScrollLine, 1, IDEBuffer_LineCount)
        IDEBuffer_DetachedScroll = _TRUE
        IDEState_RequestDraw
        __IDEInput_HandleScrollBarClick = _TRUE
        EXIT FUNCTION
    END IF

    ' Editor horizontal scrollbar.
    scrollY = IDEState_EditRect.y + IDEState_EditRect.h - 1
    scrollX = IDEState_EditRect.x + 1
    scrollW = IDEState_EditRect.w - 2
    IF mouseRow = scrollY _ANDALSO mouseCol >= scrollX _ANDALSO mouseCol <= scrollX + scrollW - 1 THEN
        IDEState_Focus = IDESTATE_FOCUS_EDITOR
        gutterW = __IDEInput_GutterW
        contentW = IDEState_EditRect.w - gutterW - 3
        IF contentW < 1 THEN contentW = 1
        barMax = __IDEInput_LongestLine - contentW + 1
        IF barMax < 1 THEN barMax = 1

        IF mouseCol = scrollX THEN
            IDEBuffer_ScrollCol = IDEBuffer_ScrollCol - 1
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_EDIT_H_LEFT
            __IDEInput_ScrollArrowCol = mouseCol
            __IDEInput_ScrollArrowRow = mouseRow
            __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
        ELSEIF mouseCol = scrollX + scrollW - 1 THEN
            IDEBuffer_ScrollCol = IDEBuffer_ScrollCol + 1
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_EDIT_H_RIGHT
            __IDEInput_ScrollArrowCol = mouseCol
            __IDEInput_ScrollArrowRow = mouseRow
            __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
        ELSE
            __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE
            IF scrollW <= 2 OR barMax = 1 THEN
                thumbPos = scrollX + _IIF(scrollW > 2, 1, 0)
            ELSEIF IDEBuffer_ScrollCol = 1 THEN
                thumbPos = scrollX + 1
            ELSEIF IDEBuffer_ScrollCol = barMax THEN
                thumbPos = scrollX + scrollW - 2
            ELSE
                ratio = (IDEBuffer_ScrollCol - 1) / (barMax - 1)
                thumbPos = scrollX + 2 + INT(ratio * (scrollW - 4))
            END IF

            IF mouseCol < thumbPos THEN
                IDEBuffer_ScrollCol = IDEBuffer_ScrollCol - contentW
            ELSEIF mouseCol > thumbPos THEN
                IDEBuffer_ScrollCol = IDEBuffer_ScrollCol + contentW
            END IF
        END IF

        IDEBuffer_ScrollCol = _CLAMP(IDEBuffer_ScrollCol, 1, barMax)
        IDEBuffer_DetachedScroll = _TRUE
        IDEState_RequestDraw
        __IDEInput_HandleScrollBarClick = _TRUE
        EXIT FUNCTION
    END IF

    ' Pane vertical scrollbar.
    IF IDEState_PaneVisible AND IDEState_PaneRect.h >= 3 THEN
        scrollX = IDEState_PaneRect.x + IDEState_PaneRect.w - 1
        scrollY = IDEState_PaneRect.y + 1
        scrollH = IDEState_PaneRect.h - 2

        IF mouseCol = scrollX _ANDALSO mouseRow >= scrollY _ANDALSO mouseRow <= scrollY + scrollH - 1 THEN
            IDEState_Focus = IDESTATE_FOCUS_PANE
            pageStep = _CLAMP(IDEState_PaneRect.h - 2, 1, 999999)
            scrollMax = __IDEInput_PaneMax

            IF mouseRow = scrollY THEN
                IDEState_PaneScroll = IDEState_PaneScroll - 1
                __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_PANE_V_UP
                __IDEInput_ScrollArrowCol = mouseCol
                __IDEInput_ScrollArrowRow = mouseRow
                __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
            ELSEIF mouseRow = scrollY + scrollH - 1 THEN
                IDEState_PaneScroll = IDEState_PaneScroll + 1
                __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_PANE_V_DOWN
                __IDEInput_ScrollArrowCol = mouseCol
                __IDEInput_ScrollArrowRow = mouseRow
                __IDEInput_ScrollArrowNextTime = TIMER + __IDEINPUT_SARROW_INITIAL_DELAY
            ELSE
                __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE
                IF scrollH <= 2 OR scrollMax = 1 THEN
                    thumbPos = scrollY + _IIF(scrollH > 2, 1, 0)
                ELSEIF IDEState_PaneScroll = 1 THEN
                    thumbPos = scrollY + 1
                ELSEIF IDEState_PaneScroll = scrollMax THEN
                    thumbPos = scrollY + scrollH - 2
                ELSE
                    ratio = (IDEState_PaneScroll - 1) / (scrollMax - 1)
                    thumbPos = scrollY + 2 + INT(ratio * (scrollH - 4))
                END IF

                IF mouseRow < thumbPos THEN
                    IDEState_PaneScroll = IDEState_PaneScroll - pageStep
                ELSEIF mouseRow > thumbPos THEN
                    IDEState_PaneScroll = IDEState_PaneScroll + pageStep
                END IF
            END IF

            IDEState_PaneScroll = _CLAMP(IDEState_PaneScroll, 1, scrollMax)
            IDEState_RequestDraw
            __IDEInput_HandleScrollBarClick = _TRUE
            EXIT FUNCTION
        END IF
    END IF
END FUNCTION

SUB __IDEInput_TickScrollArrow
    DIM gutterW AS LONG
    DIM contentW AS LONG
    DIM barMax AS LONG
    DIM scrollMax AS LONG
    DIM timeNow AS DOUBLE

    IF __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE THEN EXIT SUB

    ' Release: mouse button no longer held.
    IF _MOUSEBUTTON(1) = _FALSE THEN
        __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE
        EXIT SUB
    END IF

    ' Release: cursor moved off the arrow cell.
    IF _MOUSEX <> __IDEInput_ScrollArrowCol _ORELSE _MOUSEY <> __IDEInput_ScrollArrowRow THEN
        __IDEInput_ScrollArrowMode = __IDEINPUT_SARROW_NONE
        EXIT SUB
    END IF

    timeNow = TIMER
    ' Guard against midnight TIMER wrap (difference > 10s is clearly a wrap).
    IF __IDEInput_ScrollArrowNextTime - timeNow > 10 THEN __IDEInput_ScrollArrowNextTime = timeNow
    IF timeNow < __IDEInput_ScrollArrowNextTime THEN EXIT SUB

    __IDEInput_ScrollArrowNextTime = timeNow + __IDEINPUT_SARROW_REPEAT_INTERVAL

    SELECT CASE __IDEInput_ScrollArrowMode
        CASE __IDEINPUT_SARROW_EDIT_V_UP
            IDEBuffer_ScrollLine = _CLAMP(IDEBuffer_ScrollLine - 1, 1, IDEBuffer_LineCount)
            IDEBuffer_DetachedScroll = _TRUE
            IDEState_RequestDraw

        CASE __IDEINPUT_SARROW_EDIT_V_DOWN
            IDEBuffer_ScrollLine = _CLAMP(IDEBuffer_ScrollLine + 1, 1, IDEBuffer_LineCount)
            IDEBuffer_DetachedScroll = _TRUE
            IDEState_RequestDraw

        CASE __IDEINPUT_SARROW_EDIT_H_LEFT
            gutterW = __IDEInput_GutterW
            contentW = IDEState_EditRect.w - gutterW - 3
            IF contentW < 1 THEN contentW = 1
            barMax = __IDEInput_LongestLine - contentW + 1
            IF barMax < 1 THEN barMax = 1
            IDEBuffer_ScrollCol = _CLAMP(IDEBuffer_ScrollCol - 1, 1, barMax)
            IDEBuffer_DetachedScroll = _TRUE
            IDEState_RequestDraw

        CASE __IDEINPUT_SARROW_EDIT_H_RIGHT
            gutterW = __IDEInput_GutterW
            contentW = IDEState_EditRect.w - gutterW - 3
            IF contentW < 1 THEN contentW = 1
            barMax = __IDEInput_LongestLine - contentW + 1
            IF barMax < 1 THEN barMax = 1
            IDEBuffer_ScrollCol = _CLAMP(IDEBuffer_ScrollCol + 1, 1, barMax)
            IDEBuffer_DetachedScroll = _TRUE
            IDEState_RequestDraw

        CASE __IDEINPUT_SARROW_PANE_V_UP
            scrollMax = __IDEInput_PaneMax
            IDEState_PaneScroll = _CLAMP(IDEState_PaneScroll - 1, 1, scrollMax)
            IDEState_RequestDraw

        CASE __IDEINPUT_SARROW_PANE_V_DOWN
            scrollMax = __IDEInput_PaneMax
            IDEState_PaneScroll = _CLAMP(IDEState_PaneScroll + 1, 1, scrollMax)
            IDEState_RequestDraw
    END SELECT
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
    DIM dragHandled AS _BYTE

    DO WHILE _MOUSEINPUT
        mouseCol = _MOUSEX
        mouseRow = _MOUSEY
        wheelDelta = _MOUSEWHEEL
        btnNow = _MOUSEBUTTON(1)

        dragHandled = __IDEInput_UpdateScrollThumbDrag(mouseCol, mouseRow, btnNow)
        __IDEInput_UpdateDocDrag mouseCol, mouseRow, btnNow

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
            ELSEIF mouseRow >= 2 THEN
                IF IDEState_ActiveSubmenu > 0 _ANDALSO IDEMenu_SubHit(IDEState_ActiveMenu, IDEState_SubmenuParentItem, IDEState_ActiveSubmenu, mouseCol, mouseRow) THEN
                    newSel = IDEMenu_SubHitItem(IDEState_ActiveMenu, IDEState_SubmenuParentItem, IDEState_ActiveSubmenu, mouseRow)
                    IF newSel > 0 THEN
                        IF IDEMenu_SubItemTitle(IDEState_ActiveSubmenu, newSel) <> "---" THEN
                            IF newSel <> IDEState_SubmenuSelItem THEN
                                IDEState_SubmenuSelItem = newSel
                                IDEState_RequestDraw
                            END IF
                        END IF
                    END IF
                ELSEIF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) _ANDALSO IDEMenu_DropHitY(IDEState_ActiveMenu, mouseRow) THEN
                    newSel = IDEMenu_HitTestDrop(IDEState_ActiveMenu, mouseRow)
                    IF newSel > 0 THEN
                        IF __IDEMenu_ITitle(IDEState_ActiveMenu, newSel) <> "---" THEN
                            IF newSel <> IDEState_MenuSelItem THEN
                                IDEState_MenuSelItem = newSel
                                IF IDEMenu_ItemSubmenu(IDEState_ActiveMenu, IDEState_MenuSelItem) > 0 THEN
                                    IDEState_ActiveSubmenu = IDEMenu_ItemSubmenu(IDEState_ActiveMenu, IDEState_MenuSelItem)
                                    IDEState_SubmenuParentItem = IDEState_MenuSelItem
                                    IDEState_SubmenuSelItem = 0
                                    __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
                                ELSE
                                    IDEState_ActiveSubmenu = 0
                                    IDEState_SubmenuParentItem = 0
                                    IDEState_SubmenuSelItem = 0
                                END IF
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
                        IDEState_ActiveSubmenu = 0
                        IDEState_SubmenuParentItem = 0
                        IDEState_SubmenuSelItem = 0
                    ELSE
                        IDEState_ActiveMenu = hitMenu
                        __IDEMenu_SelectFirst IDEState_ActiveMenu
                    END IF
                    IDEState_RequestDraw
                ELSEIF IDEState_ActiveSubmenu > 0 _ANDALSO IDEMenu_SubHit(IDEState_ActiveMenu, IDEState_SubmenuParentItem, IDEState_ActiveSubmenu, mouseCol, mouseRow) THEN
                    hitItem = IDEMenu_SubHitItem(IDEState_ActiveMenu, IDEState_SubmenuParentItem, IDEState_ActiveSubmenu, mouseRow)
                    IF hitItem > 0 THEN
                        IF IDEMenu_SubItemTitle(IDEState_ActiveSubmenu, hitItem) <> "---" THEN
                            __IDEInput_PendingMenuAction = IDEMenu_SubItemAction(IDEState_ActiveSubmenu, hitItem)
                            __IDEInput_PendingMenuIdx = IDEState_ActiveMenu
                            __IDEInput_PendingMenuItem = IDEState_SubmenuParentItem
                            __IDEInput_PendingSubmenuId = IDEState_ActiveSubmenu
                            __IDEInput_PendingSubmenuItem = hitItem
                            IDEState_SubmenuSelItem = hitItem
                            IDEState_RequestDraw
                        END IF
                    END IF
                ELSEIF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) _ANDALSO IDEMenu_DropHitY(IDEState_ActiveMenu, mouseRow) THEN
                    hitItem = IDEMenu_HitTestDrop(IDEState_ActiveMenu, mouseRow)
                    IF hitItem > 0 THEN
                        IF __IDEMenu_ITitle(IDEState_ActiveMenu, hitItem) <> "---" THEN
                            IF IDEMenu_ItemSubmenu(IDEState_ActiveMenu, hitItem) > 0 THEN
                                IDEState_MenuSelItem = hitItem
                                IDEState_ActiveSubmenu = IDEMenu_ItemSubmenu(IDEState_ActiveMenu, hitItem)
                                IDEState_SubmenuParentItem = hitItem
                                IDEState_SubmenuSelItem = 0
                                __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
                                IDEState_RequestDraw
                            ELSE
                                __IDEInput_PendingMenuAction = __IDEMenu_IAction(IDEState_ActiveMenu, hitItem)
                                __IDEInput_PendingMenuIdx = IDEState_ActiveMenu
                                __IDEInput_PendingMenuItem = hitItem
                                __IDEInput_PendingSubmenuId = 0
                                __IDEInput_PendingSubmenuItem = 0
                                IDEState_MenuSelItem = hitItem
                                IDEState_RequestDraw
                            END IF
                        END IF
                    ELSE
                        ' Click landed in menu X-range but outside item rows; treat as outside click.
                        __IDEInput_ClearPendingMenuAction
                        IDEState_ActiveMenu = 0
                        IDEState_MenuSelItem = 0
                        IDEState_ActiveSubmenu = 0
                        IDEState_SubmenuParentItem = 0
                        IDEState_SubmenuSelItem = 0
                        IDEState_RequestDraw
                    END IF
                ELSE
                    __IDEInput_ClearPendingMenuAction
                    IDEState_ActiveMenu = 0
                    IDEState_MenuSelItem = 0
                    IDEState_ActiveSubmenu = 0
                    IDEState_SubmenuParentItem = 0
                    IDEState_SubmenuSelItem = 0
                    IDEState_RequestDraw
                    ' Pass click through to editor/pane below
                    IF mouseRow >= IDEState_EditRect.y AND mouseRow < IDEState_EditRect.y + IDEState_EditRect.h THEN
                        __IDEInput_ClickEditor mouseCol, mouseRow
                    END IF
                END IF
            ELSE
                ' No menu open
                IF __IDEInput_BeginScrollThumbDrag(mouseCol, mouseRow) THEN
                    ' handled by thumb-drag start
                ELSEIF __IDEInput_HandleScrollBarClick(mouseCol, mouseRow) THEN
                    ' handled by scrollbar logic
                ELSEIF mouseRow = 1 THEN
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
                    IF __IDEInput_PendingSubmenuId > 0 THEN
                        IF IDEMenu_SubHit(IDEState_ActiveMenu, __IDEInput_PendingMenuItem, __IDEInput_PendingSubmenuId, mouseCol, mouseRow) THEN
                            hitItem = IDEMenu_SubHitItem(IDEState_ActiveMenu, __IDEInput_PendingMenuItem, __IDEInput_PendingSubmenuId, mouseRow)
                            IF hitItem = __IDEInput_PendingSubmenuItem THEN
                                actionId = __IDEInput_PendingMenuAction
                            END IF
                        END IF
                    ELSEIF IDEMenu_DropHitX(IDEState_ActiveMenu, mouseCol) _ANDALSO IDEMenu_DropHitY(IDEState_ActiveMenu, mouseRow) THEN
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

SUB __IDEInput_HandleMenuKey (BYVAL keyCode AS LONG)
    DIM actionId AS LONG
    DIM subId AS LONG
    DIM ii AS LONG
    DIM accelLetter AS STRING
    DIM itemAccel AS STRING

    SELECT CASE keyCode
        CASE _KEY_UP
            IF IDEState_ActiveSubmenu > 0 THEN
                IF IDEState_SubmenuSelItem = 0 THEN IDEState_SubmenuSelItem = 1
                __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, -1
            ELSE
                IF IDEState_MenuSelItem = 0 THEN IDEState_MenuSelItem = 1
                __IDEMenu_NavSkipSep IDEState_ActiveMenu, -1
            END IF
        CASE _KEY_DOWN
            IF IDEState_ActiveSubmenu > 0 THEN
                IF IDEState_SubmenuSelItem = 0 THEN
                    IDEState_SubmenuSelItem = 0
                    __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
                ELSE
                    __IDEMenu_NavSkipSubSep IDEState_ActiveSubmenu, 1
                END IF
            ELSE
                IF IDEState_MenuSelItem = 0 THEN
                    IDEState_MenuSelItem = 0
                    __IDEMenu_NavSkipSep IDEState_ActiveMenu, 1
                ELSE
                    __IDEMenu_NavSkipSep IDEState_ActiveMenu, 1
                END IF
            END IF
        CASE _KEY_LEFT
            IF IDEState_ActiveSubmenu > 0 THEN
                IDEState_ActiveSubmenu = 0
                IDEState_SubmenuParentItem = 0
                IDEState_SubmenuSelItem = 0
                IDEState_RequestDraw
            ELSE
                IDEState_ActiveMenu = IDEState_ActiveMenu - 1
                IF IDEState_ActiveMenu < 1 THEN IDEState_ActiveMenu = IDEMENU_COUNT
                IDEState_MenuSelItem = 0
                __IDEMenu_SelectFirst IDEState_ActiveMenu
                IDEState_RequestDraw
            END IF
        CASE _KEY_RIGHT
            subId = IDEMenu_ItemSubmenu(IDEState_ActiveMenu, IDEState_MenuSelItem)
            IF subId > 0 THEN
                IDEState_ActiveSubmenu = subId
                IDEState_SubmenuParentItem = IDEState_MenuSelItem
                IF IDEState_SubmenuSelItem = 0 THEN __IDEMenu_NavSkipSubSep subId, 1
                IDEState_RequestDraw
            ELSE
                IDEState_ActiveMenu = IDEState_ActiveMenu + 1
                IF IDEState_ActiveMenu > IDEMENU_COUNT THEN IDEState_ActiveMenu = 1
                IDEState_MenuSelItem = 0
                __IDEMenu_SelectFirst IDEState_ActiveMenu
                IDEState_RequestDraw
            END IF
        CASE 13
            IF IDEState_ActiveSubmenu > 0 THEN
                IF IDEState_SubmenuSelItem > 0 THEN
                    actionId = IDEMenu_SubItemAction(IDEState_ActiveSubmenu, IDEState_SubmenuSelItem)
                    IF actionId > 0 THEN __IDEInput_RunMenuAction actionId
                END IF
            ELSEIF IDEState_MenuSelItem > 0 THEN
                subId = IDEMenu_ItemSubmenu(IDEState_ActiveMenu, IDEState_MenuSelItem)
                IF subId > 0 THEN
                    IDEState_ActiveSubmenu = subId
                    IDEState_SubmenuParentItem = IDEState_MenuSelItem
                    IDEState_SubmenuSelItem = 0
                    __IDEMenu_NavSkipSubSep subId, 1
                    IDEState_RequestDraw
                ELSE
                    actionId = __IDEMenu_IAction(IDEState_ActiveMenu, IDEState_MenuSelItem)
                    __IDEInput_RunMenuAction actionId
                END IF
            END IF
        CASE 27
            __IDEInput_ClearPendingMenuAction
            IDEState_ActiveMenu = 0
            IDEState_MenuSelItem = 0
            IDEState_ActiveSubmenu = 0
            IDEState_SubmenuParentItem = 0
            IDEState_SubmenuSelItem = 0
            IDEState_RequestDraw
        CASE ELSE
            ' Printable letter: jump to first item whose accelerator matches.
            IF keyCode >= 65 _ANDALSO keyCode <= 122 THEN
                accelLetter = UCASE$(CHR$(keyCode))
                FOR ii = 1 TO __IDEMenu_ItemCnt(IDEState_ActiveMenu)
                    itemAccel = Tui_AccelChar(__IDEMenu_ITitle(IDEState_ActiveMenu, ii))
                    IF LEN(itemAccel) > 0 _ANDALSO UCASE$(itemAccel) = accelLetter THEN
                        IDEState_MenuSelItem = ii
                        IDEState_RequestDraw
                        subId = IDEMenu_ItemSubmenu(IDEState_ActiveMenu, ii)
                        IF subId > 0 THEN
                            IDEState_ActiveSubmenu = subId
                            IDEState_SubmenuParentItem = ii
                            IDEState_SubmenuSelItem = 0
                            __IDEMenu_NavSkipSubSep subId, 1
                        ELSE
                            actionId = __IDEMenu_IAction(IDEState_ActiveMenu, ii)
                            __IDEInput_RunMenuAction actionId
                        END IF
                        EXIT FOR
                    END IF
                NEXT
            END IF
    END SELECT
END SUB

SUB __IDEInput_HandlePaneKey (BYVAL keyCode AS LONG)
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

SUB __IDEInput_HandleEditKey (BYVAL keyCode AS LONG)
    DIM insertText AS STRING
    DIM isCtrl AS _BYTE
    DIM isShift AS _BYTE
    DIM typedChar AS STRING

    isCtrl = _KEYDOWN(_KEY_LCTRL) _ORELSE _KEYDOWN(_KEY_RCTRL)
    isShift = _KEYDOWN(_KEY_LSHIFT) _ORELSE _KEYDOWN(_KEY_RSHIFT)

    IF isShift THEN
        IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
            IF NOT IDEDocs(IDEDoc_Active).selActive THEN
                IDEDocs(IDEDoc_Active).selActive = _TRUE
                IDEDocs(IDEDoc_Active).selStartLine = IDEBuffer_CurLine
                IDEDocs(IDEDoc_Active).selStartCol = IDEBuffer_CurCol
            END IF
        END IF
    ELSE
        SELECT CASE keyCode
            CASE _KEY_LEFT, _KEY_RIGHT, _KEY_UP, _KEY_DOWN, _KEY_HOME, _KEY_END, _KEY_PAGEUP, _KEY_PAGEDOWN
                IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
                    IDEDocs(IDEDoc_Active).selActive = _FALSE
                END IF
        END SELECT
    END IF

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
            IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
                IDEDoc_PushUndo IDEDoc_Active
                IDEDoc_DeleteSelection IDEDoc_Active
            ELSE
                IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active
                IDEBuffer_DeleteChar
            END IF
            IDEBack_LiveSyntaxCheck
        CASE 8
            IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
                IDEDoc_PushUndo IDEDoc_Active
                IDEDoc_DeleteSelection IDEDoc_Active
            ELSE
                IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active
                IDEBuffer_Backspace
            END IF
            IDEBack_LiveSyntaxCheck
        CASE 9
            IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active
            insertText = SPACE$(4)
            IDEBuffer_InsertText insertText
        CASE 13
            IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
                IDEDoc_PushUndo IDEDoc_Active
                IDEDoc_DeleteSelection IDEDoc_Active
            ELSE
                IF IDEDoc_Active > 0 THEN IDEDoc_PushUndo IDEDoc_Active
            END IF
            IDEBuffer_InsertLine
            IDEBuffer_LiveFormatLine IDEBuffer_CurLine - 1
            IDEBack_LiveSyntaxCheck
        CASE ELSE
            IF keyCode >= 32 AND keyCode <= 126 THEN
                IF IDEDoc_Active > 0 _ANDALSO IDEDoc_HasSelection(IDEDoc_Active) THEN
                    IDEDoc_PushUndo IDEDoc_Active
                    IDEDoc_DeleteSelection IDEDoc_Active
                END IF
                insertText = CHR$(keyCode)
                IDEBuffer_InsertText insertText
                typedChar = insertText
                IF typedChar = " " _ORELSE typedChar = ":" _ORELSE typedChar = "," _ORELSE typedChar = ")" _ORELSE typedChar = "]" _ORELSE typedChar = ";" THEN
                    IDEBuffer_LiveFormatLine IDEBuffer_CurLine
                    IDEBack_LiveSyntaxCheck
                END IF
            END IF
    END SELECT

    IF isShift THEN
        IF IDEDoc_Active > 0 AND IDEDoc_Active <= IDEDOC_MAX THEN
            IDEDocs(IDEDoc_Active).selEndLine = IDEBuffer_CurLine
            IDEDocs(IDEDoc_Active).selEndCol = IDEBuffer_CurCol
            IF IDEDocs(IDEDoc_Active).selStartLine = IDEDocs(IDEDoc_Active).selEndLine AND IDEDocs(IDEDoc_Active).selStartCol = IDEDocs(IDEDoc_Active).selEndCol THEN
                IDEDocs(IDEDoc_Active).selActive = _FALSE
            END IF
        END IF
    END IF

    IDEState_RequestDraw
END SUB

SUB IDEInput_Handle
    DIM keyCode AS LONG
    DIM wordText AS STRING
    DIM altHeld AS _BYTE
    DIM ctrlHeld AS _BYTE
    DIM shiftHeld AS _BYTE
    DIM menuIdx AS LONG
    DIM altLetter AS STRING
    DIM wmConsumed AS _BYTE
    DIM actionId AS LONG

    __IDEInput_HandleMouse
    __IDEInput_TickScrollArrow

    ' Update shared mouse position for IDEWM_DrawAll hover rendering.
    ' _MOUSEY/_MOUSEX hold the last-processed position after the queue is drained.
    Tui_MouseRow = _MOUSEY
    Tui_MouseCol = _MOUSEX

    ' When a modal WM window is running via IDEWM_RunModal it has its own event
    ' loop and blocks this path.  Guard here handles any edge-case where a modal
    ' was opened without RunModal.
    IF IDEWM_HasModal THEN EXIT SUB

    ' Sync Alt highlight state: redraw when Alt is pressed or released
    altHeld = _IIF(_KEYDOWN(_KEY_LALT) _ORELSE _KEYDOWN(_KEY_RALT), _TRUE, _FALSE)
    ctrlHeld = _IIF(_KEYDOWN(_KEY_LCTRL) _ORELSE _KEYDOWN(_KEY_RCTRL), _TRUE, _FALSE)
    shiftHeld = _IIF(_KEYDOWN(_KEY_LSHIFT) _ORELSE _KEYDOWN(_KEY_RSHIFT), _TRUE, _FALSE)
    IF altHeld <> IDEState_AltHighlight THEN
        IDEState_AltHighlight = altHeld
        IDEState_RequestDraw
    END IF

    keyCode = _KEYHIT
    IF keyCode = 0 THEN EXIT SUB

    ' Give WM focused window first crack at the key.
    wmConsumed = IDEWM_DispatchKey(keyCode)
    IF wmConsumed THEN EXIT SUB

    ' Skip raw Alt key-down/up events
    IF keyCode = _KEY_LALT _ORELSE keyCode = _KEY_RALT _ORELSE _
       keyCode = -_KEY_LALT _ORELSE keyCode = -_KEY_RALT THEN
        EXIT SUB
    END IF

    ' Alt+1..9: switch to document window directly
    IF altHeld AND keyCode >= 49 AND keyCode <= 57 THEN
        IDEDoc_ActivateByWindowNumber keyCode - 48
        IDEState_RequestDraw
        EXIT SUB
    END IF

    ' Alt+letter: switch to matching menu bar item even if another menu is open.
    IF altHeld _ANDALSO keyCode >= 32 _ANDALSO keyCode <= 126 THEN
        altLetter = UCASE$(CHR$(keyCode))
        menuIdx = MnuBar_FindByAccel(altLetter)
        IF menuIdx > 0 THEN
            IDEState_ActiveMenu = menuIdx
            __IDEMenu_SelectFirst IDEState_ActiveMenu
            IDEState_AltHighlight = _FALSE
            IDEState_RequestDraw
            EXIT SUB
        END IF
    END IF

    ' Menu open — route all keys to menu handler
    IF IDEState_ActiveMenu > 0 THEN
        __IDEInput_HandleMenuKey keyCode
        EXIT SUB
    END IF

    actionId = IDEMenu_FindShortcutAction(keyCode, ctrlHeld, altHeld, shiftHeld)
    IF actionId > 0 THEN
        __IDEInput_RunMenuAction actionId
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
            IDEBack_RunProgram
            IDEState_RequestDraw
            EXIT SUB
        CASE _KEY_F6
            IF shiftHeld THEN
                IDEDoc_Prev
            ELSE
                IDEDoc_Next
            END IF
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
            IF ctrlHeld THEN
                IF IDEDoc_Active > 0 THEN IDEDoc_ToggleZoom IDEDoc_Active
                IDEState_RequestDraw
                EXIT SUB
            END IF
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

$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'
'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'
'$INCLUDE:'ide_help.bi'
'$INCLUDE:'ide_dialog.bi'

CONST IDEMENU_COUNT = 9
CONST IDEMENU_MAX_ITEMS = 22
CONST IDEMENU_SUBMENU_NONE = 0
CONST IDEMENU_SUBMENU_FILE_RECENT = 1
CONST IDEMENU_SUBMENU_COUNT = 1
CONST IDEMENU_SUBMENU_MAX_ITEMS = 14

' File
CONST IDEACTION_FILE_NEW = 101
CONST IDEACTION_FILE_OPEN = 102
CONST IDEACTION_FILE_SAVE = 103
CONST IDEACTION_FILE_SAVEAS = 104
CONST IDEACTION_FILE_RECENT_CLEAR = 108
CONST IDEACTION_FILE_EXIT = 109
CONST IDEACTION_FILE_RECENT_BASE = 120 ' recent file N = 120 + N (1-based)

' Edit
CONST IDEACTION_EDIT_UNDO = 201
CONST IDEACTION_EDIT_REDO = 202
CONST IDEACTION_EDIT_CUT = 203
CONST IDEACTION_EDIT_COPY = 204
CONST IDEACTION_EDIT_PASTE = 205
CONST IDEACTION_EDIT_SELALL = 206
CONST IDEACTION_EDIT_DUPLINE = 207
CONST IDEACTION_EDIT_TOGCMT = 208
CONST IDEACTION_EDIT_INDINC = 209
CONST IDEACTION_EDIT_INDDEC = 210
CONST IDEACTION_EDIT_NEWSUB = 211
CONST IDEACTION_EDIT_NEWFUNC = 212

' View
CONST IDEACTION_VIEW_SUBS = 301
CONST IDEACTION_VIEW_WARNS = 302

' Search
CONST IDEACTION_SRCH_FIND = 401
CONST IDEACTION_SRCH_NEXT = 402
CONST IDEACTION_SRCH_REPLACE = 403
CONST IDEACTION_SRCH_GOTO = 404

' Run
CONST IDEACTION_RUN_START = 501
CONST IDEACTION_RUN_SYNTAX = 502
CONST IDEACTION_RUN_LINT = 503
CONST IDEACTION_RUN_FORMAT = 504
CONST IDEACTION_RUN_MAKEEXE = 505

' Debug
CONST IDEACTION_DBG_PANE = 601
CONST IDEACTION_DBG_BREAK = 602
CONST IDEACTION_DBG_CLRBRKS = 603
CONST IDEACTION_DBG_WATCHES = 604

' Options
CONST IDEACTION_OPT_PANE = 701

' Tools
CONST IDEACTION_TLS_KEYWORD = 801
CONST IDEACTION_TLS_ASCII = 802

' Help
CONST IDEACTION_HLP_KEYWORD = 901
CONST IDEACTION_HLP_ABOUT = 902

DIM SHARED __IDEMenu_Title(1 TO IDEMENU_COUNT) AS STRING
DIM SHARED __IDEMenu_TitleX(1 TO IDEMENU_COUNT) AS LONG
DIM SHARED __IDEMenu_ItemCnt(1 TO IDEMENU_COUNT) AS LONG
DIM SHARED __IDEMenu_ITitle(1 TO IDEMENU_COUNT, 1 TO IDEMENU_MAX_ITEMS) AS STRING
DIM SHARED __IDEMenu_IShort(1 TO IDEMENU_COUNT, 1 TO IDEMENU_MAX_ITEMS) AS STRING
DIM SHARED __IDEMenu_IAction(1 TO IDEMENU_COUNT, 1 TO IDEMENU_MAX_ITEMS) AS LONG
DIM SHARED __IDEMenu_ISubmenu(1 TO IDEMENU_COUNT, 1 TO IDEMENU_MAX_ITEMS) AS LONG

DIM SHARED __IDEMenu_SubTitle(1 TO IDEMENU_SUBMENU_COUNT) AS STRING
DIM SHARED __IDEMenu_SubItemCnt(1 TO IDEMENU_SUBMENU_COUNT) AS LONG
DIM SHARED __IDEMenu_SubITitle(1 TO IDEMENU_SUBMENU_COUNT, 1 TO IDEMENU_SUBMENU_MAX_ITEMS) AS STRING
DIM SHARED __IDEMenu_SubIShort(1 TO IDEMENU_SUBMENU_COUNT, 1 TO IDEMENU_SUBMENU_MAX_ITEMS) AS STRING
DIM SHARED __IDEMenu_SubIAction(1 TO IDEMENU_SUBMENU_COUNT, 1 TO IDEMENU_SUBMENU_MAX_ITEMS) AS LONG

SUB __IDEMenu_AddItem (menuIdx AS LONG, title AS STRING, shortcut AS STRING, actionId AS LONG)
    DIM n AS LONG
    n = __IDEMenu_ItemCnt(menuIdx) + 1
    IF n > IDEMENU_MAX_ITEMS THEN EXIT SUB
    __IDEMenu_ItemCnt(menuIdx) = n
    __IDEMenu_ITitle(menuIdx, n) = title
    __IDEMenu_IShort(menuIdx, n) = shortcut
    __IDEMenu_IAction(menuIdx, n) = actionId
    __IDEMenu_ISubmenu(menuIdx, n) = IDEMENU_SUBMENU_NONE
END SUB

SUB __IDEMenu_AddItemSubmenu (menuIdx AS LONG, title AS STRING, submenuId AS LONG)
    DIM n AS LONG

    n = __IDEMenu_ItemCnt(menuIdx) + 1
    IF n > IDEMENU_MAX_ITEMS THEN EXIT SUB

    __IDEMenu_ItemCnt(menuIdx) = n
    __IDEMenu_ITitle(menuIdx, n) = title
    __IDEMenu_IShort(menuIdx, n) = ""
    __IDEMenu_IAction(menuIdx, n) = 0
    __IDEMenu_ISubmenu(menuIdx, n) = submenuId
END SUB

SUB __IDEMenu_Sep (menuIdx AS LONG)
    __IDEMenu_AddItem menuIdx, "---", "", 0
END SUB

SUB __IDEMenu_SubAddItem (submenuId AS LONG, title AS STRING, shortcut AS STRING, actionId AS LONG)
    DIM n AS LONG

    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT SUB

    n = __IDEMenu_SubItemCnt(submenuId) + 1
    IF n > IDEMENU_SUBMENU_MAX_ITEMS THEN EXIT SUB

    __IDEMenu_SubItemCnt(submenuId) = n
    __IDEMenu_SubITitle(submenuId, n) = title
    __IDEMenu_SubIShort(submenuId, n) = shortcut
    __IDEMenu_SubIAction(submenuId, n) = actionId
END SUB

SUB __IDEMenu_SubSep (submenuId AS LONG)
    __IDEMenu_SubAddItem submenuId, "---", "", 0
END SUB

SUB __IDEMenu_BuildRecentSubmenu
    DIM i AS LONG

    __IDEMenu_SubItemCnt(IDEMENU_SUBMENU_FILE_RECENT) = 0
    __IDEMenu_SubTitle(IDEMENU_SUBMENU_FILE_RECENT) = "Recent Files"

    IF IDEState_RecentCount > 0 THEN
        FOR i = 1 TO IDEState_RecentCount
            __IDEMenu_SubAddItem IDEMENU_SUBMENU_FILE_RECENT, _TOSTR$(i) + "  " + IDEState_RecentFiles(i), "", IDEACTION_FILE_RECENT_BASE + i
        NEXT
        __IDEMenu_SubSep IDEMENU_SUBMENU_FILE_RECENT
        __IDEMenu_SubAddItem IDEMENU_SUBMENU_FILE_RECENT, "Clear List", "", IDEACTION_FILE_RECENT_CLEAR
    ELSE
        __IDEMenu_SubAddItem IDEMENU_SUBMENU_FILE_RECENT, "(empty)", "", 0
    END IF
END SUB

SUB __IDEMenu_SetTitle (menuIdx AS LONG, title AS STRING, xPos AS LONG)
    __IDEMenu_Title(menuIdx) = title
    __IDEMenu_TitleX(menuIdx) = xPos
END SUB

SUB __IDEMenu_BuildFileMenu
    __IDEMenu_ItemCnt(1) = 0
    __IDEMenu_AddItem 1, "New", "Ctrl+N", IDEACTION_FILE_NEW
    __IDEMenu_AddItem 1, "Open...", "Ctrl+O", IDEACTION_FILE_OPEN
    __IDEMenu_Sep 1
    __IDEMenu_AddItem 1, "Save", "F7/Ctrl+S", IDEACTION_FILE_SAVE
    __IDEMenu_AddItem 1, "Save As...", "", IDEACTION_FILE_SAVEAS
    __IDEMenu_Sep 1

    __IDEMenu_AddItemSubmenu 1, "Recent Files", IDEMENU_SUBMENU_FILE_RECENT
    __IDEMenu_Sep 1

    __IDEMenu_AddItem 1, "Exit", "Esc", IDEACTION_FILE_EXIT

    __IDEMenu_BuildRecentSubmenu
END SUB

SUB IDEMenu_RefreshFileMenu
    __IDEMenu_BuildFileMenu
    IDEState_RequestDraw
END SUB

SUB IDEMenu_Init
    DIM i AS LONG
    DIM x AS LONG

    FOR i = 1 TO IDEMENU_COUNT
        __IDEMenu_ItemCnt(i) = 0
    NEXT

    ' 3-space prefix; titles separated by 2 spaces; Help right-aligned
    x = 4
    __IDEMenu_SetTitle 1, "File", x: x = x + LEN("File") + 2
    __IDEMenu_SetTitle 2, "Edit", x: x = x + LEN("Edit") + 2
    __IDEMenu_SetTitle 3, "View", x: x = x + LEN("View") + 2
    __IDEMenu_SetTitle 4, "Search", x: x = x + LEN("Search") + 2
    __IDEMenu_SetTitle 5, "Run", x: x = x + LEN("Run") + 2
    __IDEMenu_SetTitle 6, "Debug", x: x = x + LEN("Debug") + 2
    __IDEMenu_SetTitle 7, "Options", x: x = x + LEN("Options") + 2
    __IDEMenu_SetTitle 8, "Tools", x
    __IDEMenu_SetTitle 9, "Help", IDEState_ScreenW - LEN("Help") - 1

    ' File (rebuilt separately to include recent files)
    __IDEMenu_BuildFileMenu

    ' Edit
    __IDEMenu_AddItem 2, "Undo", "Ctrl+Z", IDEACTION_EDIT_UNDO
    __IDEMenu_AddItem 2, "Redo", "Ctrl+Y", IDEACTION_EDIT_REDO
    __IDEMenu_Sep 2
    __IDEMenu_AddItem 2, "Cut", "Ctrl+X", IDEACTION_EDIT_CUT
    __IDEMenu_AddItem 2, "Copy", "Ctrl+C", IDEACTION_EDIT_COPY
    __IDEMenu_AddItem 2, "Paste", "Ctrl+V", IDEACTION_EDIT_PASTE
    __IDEMenu_AddItem 2, "Select All", "Ctrl+A", IDEACTION_EDIT_SELALL
    __IDEMenu_Sep 2
    __IDEMenu_AddItem 2, "Duplicate Line", "", IDEACTION_EDIT_DUPLINE
    __IDEMenu_Sep 2
    __IDEMenu_AddItem 2, "Toggle Comment", "", IDEACTION_EDIT_TOGCMT
    __IDEMenu_AddItem 2, "Increase Indent", "Tab", IDEACTION_EDIT_INDINC
    __IDEMenu_AddItem 2, "Decrease Indent", "", IDEACTION_EDIT_INDDEC
    __IDEMenu_Sep 2
    __IDEMenu_AddItem 2, "New SUB...", "", IDEACTION_EDIT_NEWSUB
    __IDEMenu_AddItem 2, "New FUNCTION...", "", IDEACTION_EDIT_NEWFUNC

    ' View
    __IDEMenu_AddItem 3, "SUBs/FUNCTIONs", "F2", IDEACTION_VIEW_SUBS
    __IDEMenu_Sep 3
    __IDEMenu_AddItem 3, "Warnings/Errors", "F4", IDEACTION_VIEW_WARNS

    ' Search
    __IDEMenu_AddItem 4, "Find...", "Ctrl+F", IDEACTION_SRCH_FIND
    __IDEMenu_AddItem 4, "Find Next", "Ctrl+G", IDEACTION_SRCH_NEXT
    __IDEMenu_AddItem 4, "Replace...", "Ctrl+H", IDEACTION_SRCH_REPLACE
    __IDEMenu_Sep 4
    __IDEMenu_AddItem 4, "Go to Line...", "Ctrl+L", IDEACTION_SRCH_GOTO

    ' Run
    __IDEMenu_AddItem 5, "Start", "F5", IDEACTION_RUN_START
    __IDEMenu_Sep 5
    __IDEMenu_AddItem 5, "Syntax Check", "F3", IDEACTION_RUN_SYNTAX
    __IDEMenu_AddItem 5, "Lint", "", IDEACTION_RUN_LINT
    __IDEMenu_AddItem 5, "Format Source", "F6", IDEACTION_RUN_FORMAT
    __IDEMenu_Sep 5
    __IDEMenu_AddItem 5, "Create executable only", "", IDEACTION_RUN_MAKEEXE

    ' Debug
    __IDEMenu_AddItem 6, "Debug Pane", "F8", IDEACTION_DBG_PANE
    __IDEMenu_Sep 6
    __IDEMenu_AddItem 6, "Toggle Breakpoint", "F9", IDEACTION_DBG_BREAK
    __IDEMenu_AddItem 6, "Clear All Breakpoints", "", IDEACTION_DBG_CLRBRKS
    __IDEMenu_Sep 6
    __IDEMenu_AddItem 6, "Add Watch...", "F10", IDEACTION_DBG_WATCHES

    ' Options
    __IDEMenu_AddItem 7, "Toggle Subwindow", "F8", IDEACTION_OPT_PANE

    ' Tools
    __IDEMenu_AddItem 8, "Keyword Help", "F1", IDEACTION_TLS_KEYWORD
    __IDEMenu_Sep 8
    __IDEMenu_AddItem 8, "ASCII Chart", "", IDEACTION_TLS_ASCII

    ' Help
    __IDEMenu_AddItem 9, "Keyword Help", "F1", IDEACTION_HLP_KEYWORD
    __IDEMenu_Sep 9
    __IDEMenu_AddItem 9, "About QB64-PE", "", IDEACTION_HLP_ABOUT
END SUB

FUNCTION __IDEMenu_DropW& (menuIdx AS LONG)
    DIM maxW AS LONG
    DIM i AS LONG
    DIM w AS LONG

    maxW = 0
    FOR i = 1 TO __IDEMenu_ItemCnt(menuIdx)
        IF __IDEMenu_ITitle(menuIdx, i) <> "---" THEN
            w = LEN(__IDEMenu_ITitle(menuIdx, i)) + 2
            IF LEN(__IDEMenu_IShort(menuIdx, i)) > 0 THEN
                w = w + LEN(__IDEMenu_IShort(menuIdx, i)) + 2
            END IF
            IF w > maxW THEN maxW = w
        END IF
    NEXT
    IF maxW < 16 THEN maxW = 16
    __IDEMenu_DropW = maxW + 2
END FUNCTION

FUNCTION __IDEMenu_SubDropW& (submenuId AS LONG)
    DIM maxW AS LONG
    DIM i AS LONG
    DIM w AS LONG

    maxW = 0
    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION

    FOR i = 1 TO __IDEMenu_SubItemCnt(submenuId)
        IF __IDEMenu_SubITitle(submenuId, i) <> "---" THEN
            w = LEN(__IDEMenu_SubITitle(submenuId, i)) + 2
            IF LEN(__IDEMenu_SubIShort(submenuId, i)) > 0 THEN
                w = w + LEN(__IDEMenu_SubIShort(submenuId, i)) + 2
            END IF
            IF w > maxW THEN maxW = w
        END IF
    NEXT
    IF maxW < 16 THEN maxW = 16
    __IDEMenu_SubDropW = maxW + 2
END FUNCTION

SUB __IDEMenu_DropRect (menuIdx AS LONG, rect AS Tui_Rect)
    rect.w = __IDEMenu_DropW(menuIdx)
    rect.h = __IDEMenu_ItemCnt(menuIdx) + 2
    rect.x = __IDEMenu_TitleX(menuIdx) - 2
    rect.y = 2

    IF rect.x + rect.w - 1 > IDEState_ScreenW THEN rect.x = IDEState_ScreenW - rect.w + 1
    IF rect.x < 1 THEN rect.x = 1
END SUB

SUB __IDEMenu_SubDropRect (menuIdx AS LONG, parentItem AS LONG, submenuId AS LONG, rect AS Tui_Rect)
    DIM parentRect AS Tui_Rect

    __IDEMenu_DropRect menuIdx, parentRect

    rect.w = __IDEMenu_SubDropW(submenuId)
    rect.h = __IDEMenu_SubItemCnt(submenuId) + 2
    rect.x = parentRect.x + parentRect.w - 1
    rect.y = parentRect.y + parentItem

    IF rect.x + rect.w - 1 > IDEState_ScreenW THEN
        rect.x = parentRect.x - rect.w + 1
    END IF
    IF rect.x < 1 THEN rect.x = 1

    IF rect.y + rect.h - 1 > IDEState_ScreenH THEN
        rect.y = IDEState_ScreenH - rect.h + 1
    END IF
    IF rect.y < 2 THEN rect.y = 2
END SUB

SUB IDEMenu_DrawDropdown (menuIdx AS LONG)
    DIM dropRect AS Tui_Rect
    DIM dropW AS LONG
    DIM dropH AS LONG
    DIM dropX AS LONG
    DIM i AS LONG
    DIM row AS LONG
    DIM itemText AS STRING
    DIM shortText AS STRING
    DIM isFg AS LONG
    DIM isBg AS LONG
    DIM padded AS STRING
    DIM fillRect AS Tui_Rect
    DIM shadowX AS LONG
    DIM contentText AS STRING
    DIM subId AS LONG
    DIM subRect AS Tui_Rect
    DIM subW AS LONG
    DIM subH AS LONG
    DIM subRow AS LONG
    DIM j AS LONG
    DIM subPadded AS STRING
    DIM subText AS STRING
    DIM subShort AS STRING

    __IDEMenu_DropRect menuIdx, dropRect
    dropW = dropRect.w
    dropH = dropRect.h
    dropX = dropRect.x

    fillRect.x = dropX
    fillRect.y = dropRect.y
    fillRect.w = dropW
    fillRect.h = dropH
    Tui_FillRect fillRect, " ", 0, 7

    ' Subtle right/bottom drop shadow.
    shadowX = dropX + dropW
    Tui_DrawShadowV shadowX, dropRect.y + 1, dropRect.y + dropH
    Tui_DrawShadowH dropX + 1, dropRect.y + dropH, dropW

    ' Top border
    Tui_WriteAt dropX, dropRect.y, CHR$(218) + STRING$(dropW - 2, 196) + CHR$(191), 0, 7
    ' Bottom border
    Tui_WriteAt dropX, dropRect.y + dropH - 1, CHR$(192) + STRING$(dropW - 2, 196) + CHR$(217), 0, 7

    FOR i = 1 TO __IDEMenu_ItemCnt(menuIdx)
        row = dropRect.y + i

        IF __IDEMenu_ITitle(menuIdx, i) = "---" THEN
            Tui_WriteAt dropX, row, CHR$(195) + STRING$(dropW - 2, 196) + CHR$(180), 0, 7
        ELSE
            IF i = IDEState_MenuSelItem THEN
                isFg = 15
                isBg = 1
            ELSE
                isFg = 0
                isBg = 7
            END IF

            itemText = " " + __IDEMenu_ITitle(menuIdx, i)
            shortText = __IDEMenu_IShort(menuIdx, i)
            subId = __IDEMenu_ISubmenu(menuIdx, i)

            IF LEN(shortText) > 0 THEN
                padded = Tui_PadRight(itemText, dropW - LEN(shortText) - 2)
                padded = padded + shortText + " "
            ELSEIF subId > 0 THEN
                padded = Tui_PadRight(itemText, dropW - 3)
                padded = padded + CHR$(16) + " "
            ELSE
                padded = Tui_PadRight(itemText, dropW - 2)
                padded = padded + " "
            END IF

            contentText = LEFT$(padded, dropW - 2)
            Tui_WriteAt dropX, row, CHR$(179), 0, 7
            Tui_WriteAt dropX + 1, row, contentText, isFg, isBg
            Tui_WriteAt dropX + dropW - 1, row, CHR$(179), 0, 7
        END IF
    NEXT

    IF IDEState_ActiveSubmenu > 0 _ANDALSO IDEState_SubmenuParentItem > 0 THEN
        __IDEMenu_SubDropRect menuIdx, IDEState_SubmenuParentItem, IDEState_ActiveSubmenu, subRect
        subW = subRect.w
        subH = subRect.h

        fillRect = subRect
        Tui_FillRect fillRect, " ", 0, 7

        shadowX = subRect.x + subW
        Tui_DrawShadowV shadowX, subRect.y + 1, subRect.y + subH
        Tui_DrawShadowH subRect.x + 1, subRect.y + subH, subW

        Tui_WriteAt subRect.x, subRect.y, CHR$(218) + STRING$(subW - 2, 196) + CHR$(191), 0, 7
        Tui_WriteAt subRect.x, subRect.y + subH - 1, CHR$(192) + STRING$(subW - 2, 196) + CHR$(217), 0, 7

        FOR j = 1 TO __IDEMenu_SubItemCnt(IDEState_ActiveSubmenu)
            subRow = subRect.y + j
            IF __IDEMenu_SubITitle(IDEState_ActiveSubmenu, j) = "---" THEN
                Tui_WriteAt subRect.x, subRow, CHR$(195) + STRING$(subW - 2, 196) + CHR$(180), 0, 7
            ELSE
                IF j = IDEState_SubmenuSelItem THEN
                    isFg = 15
                    isBg = 1
                ELSE
                    isFg = 0
                    isBg = 7
                END IF

                subText = " " + __IDEMenu_SubITitle(IDEState_ActiveSubmenu, j)
                subShort = __IDEMenu_SubIShort(IDEState_ActiveSubmenu, j)
                IF LEN(subShort) > 0 THEN
                    subPadded = Tui_PadRight(subText, subW - LEN(subShort) - 2)
                    subPadded = subPadded + subShort + " "
                ELSE
                    subPadded = Tui_PadRight(subText, subW - 2)
                    subPadded = subPadded + " "
                END IF

                contentText = LEFT$(subPadded, subW - 2)
                Tui_WriteAt subRect.x, subRow, CHR$(179), 0, 7
                Tui_WriteAt subRect.x + 1, subRow, contentText, isFg, isBg
                Tui_WriteAt subRect.x + subW - 1, subRow, CHR$(179), 0, 7
            END IF
        NEXT
    END IF
END SUB

FUNCTION IDEMenu_HitTestBar& (mouseCol AS LONG)
    DIM i AS LONG
    DIM titleEnd AS LONG

    FOR i = 1 TO IDEMENU_COUNT
        titleEnd = __IDEMenu_TitleX(i) + LEN(__IDEMenu_Title(i)) - 1
        IF mouseCol >= __IDEMenu_TitleX(i) - 1 _ANDALSO mouseCol <= titleEnd + 1 THEN
            IDEMenu_HitTestBar = i
            EXIT FUNCTION
        END IF
    NEXT

    IDEMenu_HitTestBar = 0
END FUNCTION

FUNCTION IDEMenu_HitTestDrop& (menuIdx AS LONG, mouseRow AS LONG)
    DIM itemRow AS LONG
    DIM dropRect AS Tui_Rect

    __IDEMenu_DropRect menuIdx, dropRect
    itemRow = mouseRow - dropRect.y
    IF itemRow >= 1 _ANDALSO itemRow <= __IDEMenu_ItemCnt(menuIdx) THEN
        IDEMenu_HitTestDrop = itemRow
    ELSE
        IDEMenu_HitTestDrop = 0
    END IF
END FUNCTION

FUNCTION IDEMenu_DropHitX& (menuIdx AS LONG, mouseCol AS LONG)
    DIM dropRect AS Tui_Rect
    __IDEMenu_DropRect menuIdx, dropRect
    IDEMenu_DropHitX = _IIF(mouseCol >= dropRect.x _ANDALSO mouseCol < dropRect.x + dropRect.w, -1, 0)
END FUNCTION

FUNCTION IDEMenu_DropHitY%% (menuIdx AS LONG, mouseRow AS LONG)
    DIM dropRect AS Tui_Rect
    __IDEMenu_DropRect menuIdx, dropRect
    IDEMenu_DropHitY = _IIF(mouseRow >= dropRect.y _ANDALSO mouseRow < dropRect.y + dropRect.h, _TRUE, _FALSE)
END FUNCTION

FUNCTION IDEMenu_ItemSubmenu& (menuIdx AS LONG, itemIdx AS LONG)
    IF menuIdx < 1 _ORELSE menuIdx > IDEMENU_COUNT THEN EXIT FUNCTION
    IF itemIdx < 1 _ORELSE itemIdx > __IDEMenu_ItemCnt(menuIdx) THEN EXIT FUNCTION
    IDEMenu_ItemSubmenu = __IDEMenu_ISubmenu(menuIdx, itemIdx)
END FUNCTION

FUNCTION IDEMenu_SubHit%% (menuIdx AS LONG, parentItem AS LONG, submenuId AS LONG, mouseCol AS LONG, mouseRow AS LONG)
    DIM subRect AS Tui_Rect

    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION
    __IDEMenu_SubDropRect menuIdx, parentItem, submenuId, subRect
    IDEMenu_SubHit = _IIF(mouseCol >= subRect.x _ANDALSO mouseCol < subRect.x + subRect.w _ANDALSO mouseRow >= subRect.y _ANDALSO mouseRow < subRect.y + subRect.h, _TRUE, _FALSE)
END FUNCTION

FUNCTION IDEMenu_SubHitItem& (menuIdx AS LONG, parentItem AS LONG, submenuId AS LONG, mouseRow AS LONG)
    DIM subRect AS Tui_Rect
    DIM itemRow AS LONG

    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION
    __IDEMenu_SubDropRect menuIdx, parentItem, submenuId, subRect
    itemRow = mouseRow - subRect.y
    IF itemRow >= 1 _ANDALSO itemRow <= __IDEMenu_SubItemCnt(submenuId) THEN
        IDEMenu_SubHitItem = itemRow
    END IF
END FUNCTION

FUNCTION IDEMenu_SubItemTitle$ (submenuId AS LONG, itemIdx AS LONG)
    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION
    IF itemIdx < 1 _ORELSE itemIdx > __IDEMenu_SubItemCnt(submenuId) THEN EXIT FUNCTION
    IDEMenu_SubItemTitle = __IDEMenu_SubITitle(submenuId, itemIdx)
END FUNCTION

FUNCTION IDEMenu_SubItemAction& (submenuId AS LONG, itemIdx AS LONG)
    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION
    IF itemIdx < 1 _ORELSE itemIdx > __IDEMenu_SubItemCnt(submenuId) THEN EXIT FUNCTION
    IDEMenu_SubItemAction = __IDEMenu_SubIAction(submenuId, itemIdx)
END FUNCTION

FUNCTION IDEMenu_SubItemCount& (submenuId AS LONG)
    IF submenuId < 1 _ORELSE submenuId > IDEMENU_SUBMENU_COUNT THEN EXIT FUNCTION
    IDEMenu_SubItemCount = __IDEMenu_SubItemCnt(submenuId)
END FUNCTION

SUB __IDEMenu_NotImpl (feature AS STRING)
    IDEState_SetStatus feature + " not yet implemented"
END SUB

FUNCTION __IDEMenu_Confirm%% (title AS STRING, message AS STRING)
    __IDEMenu_Confirm = _IIF(_MESSAGEBOX(title, message, "yesno", "warning") = 1, _TRUE, _FALSE)
END FUNCTION

FUNCTION __IDEMenu_Prompt$ (title AS STRING, message AS STRING, defaultText AS STRING)
    __IDEMenu_Prompt = Tui_Prompt(title, message, defaultText)
    IF Tui_PromptCancelled THEN __IDEMenu_Prompt = ""
END FUNCTION

FUNCTION __IDEMenu_OpenSourcePath$ ()
    __IDEMenu_OpenSourcePath = _OPENFILEDIALOG$("Open Source File", _STARTDIR$, "*.bas|*.BAS|*.Bas|*.bi|*.BI|*.Bi|*.bm|*.BM|*.Bm", "QB Source Files", 0)
END FUNCTION

FUNCTION __IDEMenu_SaveSourcePath$ (defaultPath AS STRING)
    IF LEN(_TRIM$(defaultPath)) = 0 THEN defaultPath = "untitled.bas"
    __IDEMenu_SaveSourcePath = _SAVEFILEDIALOG$("Save Source File", defaultPath, "*.bas|*.BAS|*.Bas|*.bi|*.BI|*.Bi|*.bm|*.BM|*.Bm", "QB Source Files")
END FUNCTION

SUB IDEMenu_DispatchAction (actionId AS LONG)
    DIM pathText AS STRING
    DIM lineNum AS LONG
    DIM wordText AS STRING
    DIM recentIdx AS LONG

    SELECT CASE actionId
        ' --- File ---
        CASE IDEACTION_FILE_NEW
            IF IDEBuffer_Dirty THEN
                IF __IDEMenu_Confirm("New File", "Discard unsaved changes?") = 0 THEN EXIT SUB
            END IF
            IDEBuffer_New ""
            IDEState_SetStatus "New file"

        CASE IDEACTION_FILE_OPEN
            pathText = _TRIM$(__IDEMenu_OpenSourcePath)
            IF LEN(pathText) > 0 THEN
                IF IDEBuffer_LoadPath(pathText) THEN
                    IDEState_AddRecent pathText
                    IDEState_SaveRecent
                    IDEMenu_RefreshFileMenu
                    IDEState_SetStatus "Opened " + IDEBuffer_FilePath
                ELSE
                    IDEState_SetStatus "Could not open " + pathText
                END IF
            END IF

        CASE IDEACTION_FILE_SAVE
            IF LEN(IDEBuffer_FilePath) = 0 THEN
                pathText = _TRIM$(__IDEMenu_SaveSourcePath("untitled.bas"))
                IF LEN(pathText) > 0 THEN
                    IDEBuffer_FilePath = pathText
                    IDEBuffer_FileName = __IDEBuffer_BaseName(IDEBuffer_FilePath)
                ELSE
                    EXIT SUB
                END IF
            END IF
            IF IDEBuffer_Save THEN
                IDEState_AddRecent IDEBuffer_FilePath
                IDEState_SaveRecent
                IDEMenu_RefreshFileMenu
                IDEState_SetStatus "Saved " + IDEBuffer_FilePath
            ELSE
                IDEState_SetStatus "Save failed"
            END IF

        CASE IDEACTION_FILE_SAVEAS
            pathText = _TRIM$(__IDEMenu_SaveSourcePath(IDEBuffer_FilePath))
            IF LEN(pathText) > 0 THEN
                IDEBuffer_FilePath = pathText
                IDEBuffer_FileName = __IDEBuffer_BaseName(IDEBuffer_FilePath)
                IF IDEBuffer_Save THEN
                    IDEState_AddRecent IDEBuffer_FilePath
                    IDEState_SaveRecent
                    IDEMenu_RefreshFileMenu
                    IDEState_SetStatus "Saved " + IDEBuffer_FilePath
                ELSE
                    IDEState_SetStatus "Save failed"
                END IF
            END IF

        CASE IDEACTION_FILE_EXIT
            IF IDEBuffer_Dirty THEN
                IF __IDEMenu_Confirm("Exit", "Discard unsaved changes?") = 0 THEN EXIT SUB
            END IF
            IDEState_ShouldQuit = _TRUE

        CASE IDEACTION_FILE_RECENT_CLEAR
            IF IDEState_RecentCount > 0 THEN
                IF __IDEMenu_Confirm("Recent Files", "Clear all recent files?") = 0 THEN EXIT SUB
                IDEState_ClearRecent
                IDEState_SaveRecent
                IDEMenu_RefreshFileMenu
                IDEState_SetStatus "Recent file list cleared"
            END IF

        CASE IDEACTION_FILE_RECENT_BASE + 1 TO IDEACTION_FILE_RECENT_BASE + IDESTATE_MAX_RECENT
            recentIdx = actionId - IDEACTION_FILE_RECENT_BASE
            IF recentIdx >= 1 _ANDALSO recentIdx <= IDEState_RecentCount THEN
                pathText = IDEState_RecentFiles(recentIdx)
                IF IDEBuffer_Dirty THEN
                    IF __IDEMenu_Confirm("Open Recent", "Discard unsaved changes?") = 0 THEN EXIT SUB
                END IF
                IF IDEBuffer_LoadPath(pathText) THEN
                    IDEState_AddRecent pathText
                    IDEState_SaveRecent
                    IDEMenu_RefreshFileMenu
                    IDEState_SetStatus "Opened " + IDEBuffer_FilePath
                ELSE
                    IDEState_RemoveRecentAt recentIdx
                    IDEState_SaveRecent
                    IDEMenu_RefreshFileMenu
                    IDEState_SetStatus "Could not open " + pathText
                END IF
            END IF

            ' --- Edit ---
        CASE IDEACTION_EDIT_UNDO
            __IDEMenu_NotImpl "Undo"

        CASE IDEACTION_EDIT_REDO
            __IDEMenu_NotImpl "Redo"

        CASE IDEACTION_EDIT_CUT
            __IDEMenu_NotImpl "Cut"

        CASE IDEACTION_EDIT_COPY
            __IDEMenu_NotImpl "Copy"

        CASE IDEACTION_EDIT_PASTE
            __IDEMenu_NotImpl "Paste"

        CASE IDEACTION_EDIT_SELALL
            __IDEMenu_NotImpl "Select All"

        CASE IDEACTION_EDIT_DUPLINE
            IDEBuffer_DupLine
            IDEState_SetStatus "Line duplicated"

        CASE IDEACTION_EDIT_TOGCMT
            IDEBuffer_ToggleComment
            IDEState_SetStatus "Comment toggled"

        CASE IDEACTION_EDIT_INDINC
            IDEBuffer_IndentLine _TRUE
            IDEState_SetStatus "Indent increased"

        CASE IDEACTION_EDIT_INDDEC
            IDEBuffer_IndentLine _FALSE
            IDEState_SetStatus "Indent decreased"

        CASE IDEACTION_EDIT_NEWSUB
            pathText = _TRIM$(__IDEMenu_Prompt("New SUB", "Enter SUB name", ""))
            IF LEN(pathText) > 0 THEN
                IDEBuffer_InsertProcStub _TRIM$(pathText), _FALSE
                IDEState_SetStatus "SUB scaffold inserted"
            END IF

        CASE IDEACTION_EDIT_NEWFUNC
            pathText = _TRIM$(__IDEMenu_Prompt("New FUNCTION", "Enter FUNCTION name", ""))
            IF LEN(pathText) > 0 THEN
                IDEBuffer_InsertProcStub _TRIM$(pathText), _TRUE
                IDEState_SetStatus "FUNCTION scaffold inserted"
            END IF

            ' --- View ---
        CASE IDEACTION_VIEW_SUBS
            IDEState_CyclePane

        CASE IDEACTION_VIEW_WARNS
            IDEState_ShowPaneMode IDESTATE_PANE_DIAG
            IDEState_Focus = IDESTATE_FOCUS_PANE

            ' --- Search ---
        CASE IDEACTION_SRCH_FIND
            __IDEMenu_NotImpl "Find"

        CASE IDEACTION_SRCH_NEXT
            __IDEMenu_NotImpl "Find Next"

        CASE IDEACTION_SRCH_REPLACE
            __IDEMenu_NotImpl "Replace"

        CASE IDEACTION_SRCH_GOTO
            pathText = _TRIM$(__IDEMenu_Prompt("Go to Line", "Enter line number", ""))
            IF LEN(pathText) > 0 THEN
                lineNum = VAL(pathText)
                IF lineNum >= 1 _ANDALSO lineNum <= IDEBuffer_LineCount THEN
                    IDEBuffer_GotoLine lineNum
                    IDEState_SetStatus "Line " + _TOSTR$(lineNum)
                ELSE
                    IDEState_SetStatus "Invalid line number"
                END IF
            END IF

            ' --- Run ---
        CASE IDEACTION_RUN_START
            IDEBack_RunProgram

        CASE IDEACTION_RUN_SYNTAX
            IDEBack_CheckSyntax

        CASE IDEACTION_RUN_LINT
            IDEBack_RunLint

        CASE IDEACTION_RUN_FORMAT
            IDEBack_Format

        CASE IDEACTION_RUN_MAKEEXE
            IDEBack_CreateExecutableOnly

            ' --- Debug ---
        CASE IDEACTION_DBG_PANE
            IDEState_CyclePane

        CASE IDEACTION_DBG_BREAK
            IDEState_ToggleBreak IDEBuffer_CurLine
            IDEBack_ShowDebug

        CASE IDEACTION_DBG_CLRBRKS
            IDEState_ClearBreakpoints
            IDEBack_ShowDebug
            IDEState_SetStatus "All breakpoints cleared"

        CASE IDEACTION_DBG_WATCHES
            wordText = IDEBuffer_CurrentWord
            IF LEN(wordText) > 0 THEN
                IDEState_AddWatch wordText
                IDEBack_ShowDebug
                IDEState_SetStatus "Watching: " + wordText
            ELSE
                __IDEMenu_NotImpl "Add Watch (no symbol under cursor)"
            END IF

            ' --- Options ---
        CASE IDEACTION_OPT_PANE
            IF IDEState_PaneVisible THEN
                IDEState_HidePane
            ELSE
                IDEState_ShowPaneMode IDEState_PaneMode
                IDEState_Focus = IDESTATE_FOCUS_PANE
            END IF

            ' --- Tools ---
        CASE IDEACTION_TLS_KEYWORD
            IDEHelp_ShowCurrent

        CASE IDEACTION_TLS_ASCII
            __IDEMenu_NotImpl "ASCII Chart"

            ' --- Help ---
        CASE IDEACTION_HLP_KEYWORD
            IDEHelp_ShowCurrent

        CASE IDEACTION_HLP_ABOUT
            _MESSAGEBOX "About QB64-PE", "QB64-PE Compiler IDE (Rewrite)", "info"

        CASE ELSE
            IDEState_SetStatus "Unknown action " + _TOSTR$(actionId)
    END SELECT

    IDEState_RequestDraw
END SUB


' File

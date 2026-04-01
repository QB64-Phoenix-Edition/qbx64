$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'
'$INCLUDE:'ide_state.bi'
'$INCLUDE:'ide_buffer.bi'
'$INCLUDE:'ide_back.bi'

CONST IDEMENU_COUNT = 9
CONST IDEMENU_MAX_ITEMS = 22

' File
CONST IDEACTION_FILE_NEW = 101
CONST IDEACTION_FILE_OPEN = 102
CONST IDEACTION_FILE_SAVE = 103
CONST IDEACTION_FILE_SAVEAS = 104
CONST IDEACTION_FILE_EXIT = 109
CONST IDEACTION_FILE_RECENT_BASE = 120    ' recent file N = 120 + N (1-based)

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

SUB __IDEMenu_AddItem (menuIdx AS LONG, title AS STRING, shortcut AS STRING, actionId AS LONG)
    DIM n AS LONG
    n = __IDEMenu_ItemCnt(menuIdx) + 1
    IF n > IDEMENU_MAX_ITEMS THEN EXIT SUB
    __IDEMenu_ItemCnt(menuIdx) = n
    __IDEMenu_ITitle(menuIdx, n) = title
    __IDEMenu_IShort(menuIdx, n) = shortcut
    __IDEMenu_IAction(menuIdx, n) = actionId
END SUB

SUB __IDEMenu_Sep (menuIdx AS LONG)
    __IDEMenu_AddItem menuIdx, "---", "", 0
END SUB

SUB __IDEMenu_SetTitle (menuIdx AS LONG, title AS STRING, xPos AS LONG)
    __IDEMenu_Title(menuIdx) = title
    __IDEMenu_TitleX(menuIdx) = xPos
END SUB

SUB __IDEMenu_BuildFileMenu
    DIM i AS LONG

    __IDEMenu_ItemCnt(1) = 0
    __IDEMenu_AddItem 1, "New", "Ctrl+N", IDEACTION_FILE_NEW
    __IDEMenu_AddItem 1, "Open...", "Ctrl+O", IDEACTION_FILE_OPEN
    __IDEMenu_Sep 1
    __IDEMenu_AddItem 1, "Save", "F7/Ctrl+S", IDEACTION_FILE_SAVE
    __IDEMenu_AddItem 1, "Save As...", "", IDEACTION_FILE_SAVEAS
    __IDEMenu_Sep 1

    IF IDEState_RecentCount > 0 THEN
        FOR i = 1 TO IDEState_RecentCount
            __IDEMenu_AddItem 1, _TOSTR$(i) + "  " + IDEState_RecentFiles(i), "", IDEACTION_FILE_RECENT_BASE + i
        NEXT
        __IDEMenu_Sep 1
    END IF

    __IDEMenu_AddItem 1, "Exit", "Esc", IDEACTION_FILE_EXIT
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
    __IDEMenu_AddItem 5, "Start", "F6", IDEACTION_RUN_START
    __IDEMenu_Sep 5
    __IDEMenu_AddItem 5, "Syntax Check", "F3", IDEACTION_RUN_SYNTAX
    __IDEMenu_AddItem 5, "Lint", "", IDEACTION_RUN_LINT
    __IDEMenu_AddItem 5, "Format Source", "F5", IDEACTION_RUN_FORMAT
    __IDEMenu_Sep 5
    __IDEMenu_AddItem 5, "Create EXE only", "", IDEACTION_RUN_MAKEEXE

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

SUB IDEMenu_DrawDropdown (menuIdx AS LONG)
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
    DIM shadowY AS LONG
    DIM contentText AS STRING

    dropW = __IDEMenu_DropW(menuIdx)
    dropH = __IDEMenu_ItemCnt(menuIdx) + 2
    dropX = __IDEMenu_TitleX(menuIdx) - 2

    IF dropX + dropW - 1 > IDEState_ScreenW THEN
        dropX = IDEState_ScreenW - dropW + 1
    END IF
    IF dropX < 1 THEN dropX = 1

    fillRect.x = dropX
    fillRect.y = 2
    fillRect.w = dropW
    fillRect.h = dropH
    Tui_FillRect fillRect, " ", 0, 7

    ' Subtle right/bottom drop shadow.
    shadowX = dropX + dropW
    FOR shadowY = 3 TO 2 + dropH
        Tui_WriteAt shadowX, shadowY, " ", 0, 2
    NEXT
    IF 2 + dropH <= IDEState_ScreenH THEN
        Tui_WriteAt dropX + 1, 2 + dropH, STRING$(dropW, " "), 0, 2
    END IF

    ' Top border
    Tui_WriteAt dropX, 2, CHR$(218) + STRING$(dropW - 2, 196) + CHR$(191), 0, 7
    ' Bottom border
    Tui_WriteAt dropX, 2 + dropH - 1, CHR$(192) + STRING$(dropW - 2, 196) + CHR$(217), 0, 7

    FOR i = 1 TO __IDEMenu_ItemCnt(menuIdx)
        row = 2 + i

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

            IF LEN(shortText) > 0 THEN
                padded = Tui_PadRight(itemText, dropW - LEN(shortText) - 2)
                padded = padded + shortText + " "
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

    itemRow = mouseRow - 2
    IF itemRow >= 1 _ANDALSO itemRow <= __IDEMenu_ItemCnt(menuIdx) THEN
        IDEMenu_HitTestDrop = itemRow
    ELSE
        IDEMenu_HitTestDrop = 0
    END IF
END FUNCTION

FUNCTION IDEMenu_DropHitX& (menuIdx AS LONG, mouseCol AS LONG)
    DIM dropW AS LONG
    DIM dropX AS LONG

    dropW = __IDEMenu_DropW(menuIdx)
    dropX = __IDEMenu_TitleX(menuIdx) - 2
    IF dropX + dropW - 1 > IDEState_ScreenW THEN
        dropX = IDEState_ScreenW - dropW + 1
    END IF
    IF dropX < 1 THEN dropX = 1

    IDEMenu_DropHitX = _IIF(mouseCol >= dropX _ANDALSO mouseCol < dropX + dropW, -1, 0)
END FUNCTION

SUB __IDEMenu_NotImpl (feature AS STRING)
    IDEState_SetStatus feature + " not yet implemented"
END SUB

FUNCTION __IDEMenu_Confirm%% (title AS STRING, message AS STRING)
    __IDEMenu_Confirm = _IIF(_MESSAGEBOX(title, message, "yesno", "warning") = 1, _TRUE, _FALSE)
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
            pathText = _TRIM$(_INPUTBOX$("New SUB", "Enter SUB name", ""))
            IF LEN(pathText) > 0 THEN
                IDEBuffer_InsertProcStub _TRIM$(pathText), _FALSE
                IDEState_SetStatus "SUB scaffold inserted"
            END IF

        CASE IDEACTION_EDIT_NEWFUNC
            pathText = _TRIM$(_INPUTBOX$("New FUNCTION", "Enter FUNCTION name", ""))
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
            pathText = _TRIM$(_INPUTBOX$("Go to Line", "Enter line number", ""))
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
            __IDEMenu_NotImpl "Create EXE only"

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

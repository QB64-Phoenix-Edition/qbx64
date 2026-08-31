$INCLUDEONCE

'$INCLUDE:'ide_tui.bi'
'$INCLUDE:'ide_settings.bi'

CONST IDESTATE_PANE_NONE = 0
CONST IDESTATE_FOCUS_EDITOR = 1
CONST IDESTATE_FOCUS_PANE = 2

CONST IDESTATE_PANE_DIAG = 1
CONST IDESTATE_PANE_HELP = 2
CONST IDESTATE_PANE_DEBUG = 3

CONST IDESTATE_DIAG_ERROR = 1
CONST IDESTATE_DIAG_WARN = 2
CONST IDESTATE_DIAG_INFO = 3

TYPE IDEState_Diagnostic
    severity AS LONG
    lineNumber AS LONG
    message AS STRING
END TYPE

DIM SHARED IDEState_ScreenW AS LONG
DIM SHARED IDEState_ScreenH AS LONG
DIM SHARED IDEState_EditRect AS Tui_Rect
DIM SHARED IDEState_PaneRect AS Tui_Rect
DIM SHARED IDEState_StatusRect AS Tui_Rect
DIM SHARED IDEState_InfoRect AS Tui_Rect
DIM SHARED IDEState_Focus AS LONG
DIM SHARED IDEState_PaneMode AS LONG
DIM SHARED IDEState_PaneScroll AS LONG
DIM SHARED IDEState_PaneVisible AS _BYTE
DIM SHARED IDEState_StatusText AS STRING
DIM SHARED IDEState_HelpTopic AS STRING
DIM SHARED IDEState_DebugText AS STRING
DIM SHARED IDEState_CompilerExe AS STRING
DIM SHARED IDEState_RunBinary AS STRING
DIM SHARED IDEState_ShouldQuit AS _BYTE
DIM SHARED IDEState_NeedsDraw AS _BYTE
DIM SHARED IDEState_SyntaxReady AS _BYTE
DIM SHARED IDEState_LintReady AS _BYTE
DIM SHARED IDEState_SyntaxOk AS _BYTE
DIM SHARED IDEState_ActiveMenu AS LONG
DIM SHARED IDEState_MenuSelItem AS LONG
DIM SHARED IDEState_ActiveSubmenu AS LONG
DIM SHARED IDEState_SubmenuSelItem AS LONG
DIM SHARED IDEState_SubmenuParentItem AS LONG
DIM SHARED IDEState_AltHighlight AS _BYTE

CONST IDESTATE_MAX_RECENT = 10
REDIM SHARED IDEState_RecentFiles(1 TO IDESTATE_MAX_RECENT) AS STRING
DIM SHARED IDEState_RecentCount AS LONG

REDIM SHARED IDEState_Diags(1 TO 1) AS IDEState_Diagnostic
DIM SHARED IDEState_DiagCount AS LONG

REDIM SHARED IDEState_HelpLines(1 TO 1) AS STRING
DIM SHARED IDEState_HelpCount AS LONG

REDIM SHARED IDEState_Breaks(1 TO 1) AS LONG
DIM SHARED IDEState_BreakCount AS LONG

REDIM SHARED IDEState_Watches(1 TO 1) AS STRING
DIM SHARED IDEState_WatchCount AS LONG

SUB IDEState_RequestDraw
    IDEState_NeedsDraw = _TRUE
END SUB

SUB IDEState_UpdateLayout
    DIM mainBottom AS LONG
    DIM paneHeight AS LONG

    paneHeight = 0
    IF IDEState_PaneVisible THEN paneHeight = IDEState_ScreenH \ 2

    mainBottom = IDEState_ScreenH - paneHeight
    IF mainBottom < 16 THEN mainBottom = 16

    IDEState_EditRect.x = 1
    IDEState_EditRect.y = 2
    IDEState_EditRect.w = IDEState_ScreenW
    IDEState_EditRect.h = mainBottom - 6
    IF IDEState_EditRect.h < 8 THEN IDEState_EditRect.h = 8

    IDEState_StatusRect.x = 1
    IDEState_StatusRect.y = mainBottom - 4
    IDEState_StatusRect.w = IDEState_ScreenW
    IDEState_StatusRect.h = 5

    IDEState_InfoRect.x = 1
    IDEState_InfoRect.y = IDEState_ScreenH
    IDEState_InfoRect.w = IDEState_ScreenW
    IDEState_InfoRect.h = 1

    IF IDEState_PaneVisible THEN
        IDEState_PaneRect.x = 1
        IDEState_PaneRect.y = mainBottom + 1
        IDEState_PaneRect.w = IDEState_ScreenW
        IDEState_PaneRect.h = IDEState_ScreenH - mainBottom - 1
    ELSE
        IDEState_PaneRect.x = 1
        IDEState_PaneRect.y = 0
        IDEState_PaneRect.w = IDEState_ScreenW
        IDEState_PaneRect.h = 0
        IF IDEState_Focus = IDESTATE_FOCUS_PANE THEN IDEState_Focus = IDESTATE_FOCUS_EDITOR
    END IF
END SUB

SUB IDEState_SetStatus (BYVAL text AS STRING)
    IDEState_StatusText = text
    IDEState_RequestDraw
END SUB

SUB IDEState_ShowPaneMode (BYVAL paneMode AS LONG)
    IDEState_PaneMode = paneMode
    IDEState_PaneVisible = _TRUE
    IDEState_PaneScroll = 1
    IDEState_UpdateLayout
    IDEState_RequestDraw
END SUB

SUB IDEState_HidePane
    IDEState_PaneVisible = _FALSE
    IDEState_UpdateLayout
    IDEState_RequestDraw
END SUB

SUB IDEState_Init
    IDEState_ScreenW = _WIDTH
    IDEState_ScreenH = _HEIGHT
    IF IDEState_ScreenW < 80 THEN IDEState_ScreenW = 80
    IF IDEState_ScreenH < 25 THEN IDEState_ScreenH = 25

    IDEState_Focus = IDESTATE_FOCUS_EDITOR
    IDEState_PaneMode = IDESTATE_PANE_DIAG
    IDEState_PaneScroll = 1
    IDEState_PaneVisible = _FALSE
    IDEState_DebugText = "Debugger UI is present. Runtime stepping is still pending."
    IDEState_ShouldQuit = _FALSE
    IDEState_NeedsDraw = _TRUE
    IDEState_SyntaxReady = _FALSE
    IDEState_LintReady = _FALSE
    IDEState_SyntaxOk = _FALSE
    IDEState_ActiveMenu = 0
    IDEState_MenuSelItem = 0
    IDEState_ActiveSubmenu = 0
    IDEState_SubmenuSelItem = 0
    IDEState_SubmenuParentItem = 0
    IDEState_AltHighlight = _FALSE
    IDEState_RecentCount = 0
    IDEState_UpdateLayout

    IDEState_ClearDiag
    IDEState_ClearHelp
    IDEState_SetStatus "QB64-PE rewrite IDE ready."
END SUB

SUB IDEState_CyclePane
    IF IDEState_PaneVisible = _FALSE THEN
        IDEState_ShowPaneMode IDESTATE_PANE_DIAG
        EXIT SUB
    END IF

    IDEState_PaneMode = IDEState_PaneMode + 1
    IF IDEState_PaneMode > IDESTATE_PANE_DEBUG THEN
        IDEState_HidePane
        EXIT SUB
    END IF

    IDEState_PaneScroll = 1
    IDEState_RequestDraw
END SUB

SUB IDEState_ClearDiag
    IDEState_DiagCount = 0
    REDIM IDEState_Diags(1 TO 1) AS IDEState_Diagnostic
    IDEState_RequestDraw
END SUB

SUB IDEState_AddDiag (BYVAL severity AS LONG, BYVAL lineNumber AS LONG, BYVAL message AS STRING)
    IDEState_DiagCount = IDEState_DiagCount + 1
    IF IDEState_DiagCount > UBOUND(IDEState_Diags) THEN
        REDIM _PRESERVE IDEState_Diags(1 TO UBOUND(IDEState_Diags) + 32) AS IDEState_Diagnostic
    END IF

    IDEState_Diags(IDEState_DiagCount).severity = severity
    IDEState_Diags(IDEState_DiagCount).lineNumber = lineNumber
    IDEState_Diags(IDEState_DiagCount).message = message
    IDEState_RequestDraw
END SUB

FUNCTION IDEState_GetDiagLevel& (BYVAL lineNumber AS LONG)
    DIM i AS LONG
    DIM level AS LONG

    level = 0
    FOR i = 1 TO IDEState_DiagCount
        IF IDEState_Diags(i).lineNumber = lineNumber THEN
            IF level = 0 OR IDEState_Diags(i).severity < level THEN
                level = IDEState_Diags(i).severity
            END IF
        END IF
    NEXT

    IDEState_GetDiagLevel = level
END FUNCTION

SUB IDEState_ClearHelp
    IDEState_HelpTopic = ""
    IDEState_HelpCount = 0
    REDIM IDEState_HelpLines(1 TO 1) AS STRING
    IDEState_RequestDraw
END SUB

SUB IDEState_AddHelpLine (BYVAL text AS STRING)
    IDEState_HelpCount = IDEState_HelpCount + 1
    IF IDEState_HelpCount > UBOUND(IDEState_HelpLines) THEN
        REDIM _PRESERVE IDEState_HelpLines(1 TO UBOUND(IDEState_HelpLines) + 64) AS STRING
    END IF

    IDEState_HelpLines(IDEState_HelpCount) = text
    IDEState_RequestDraw
END SUB

FUNCTION IDEState_HasBreak%% (BYVAL lineNumber AS LONG)
    DIM i AS LONG

    FOR i = 1 TO IDEState_BreakCount
        IF IDEState_Breaks(i) = lineNumber THEN
            IDEState_HasBreak = _TRUE
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB IDEState_ToggleBreak (BYVAL lineNumber AS LONG)
    DIM i AS LONG
    DIM removeIdx AS LONG

    FOR i = 1 TO IDEState_BreakCount
        IF IDEState_Breaks(i) = lineNumber THEN
            removeIdx = i
            FOR i = removeIdx TO IDEState_BreakCount - 1
                IDEState_Breaks(i) = IDEState_Breaks(i + 1)
            NEXT
            IDEState_BreakCount = IDEState_BreakCount - 1
            IDEState_SetStatus "Breakpoint removed from line " + _TOSTR$(lineNumber)
            IDEState_RequestDraw
            EXIT SUB
        END IF
    NEXT

    IDEState_BreakCount = IDEState_BreakCount + 1
    IF IDEState_BreakCount > UBOUND(IDEState_Breaks) THEN
        REDIM _PRESERVE IDEState_Breaks(1 TO UBOUND(IDEState_Breaks) + 32) AS LONG
    END IF
    IDEState_Breaks(IDEState_BreakCount) = lineNumber
    IDEState_SetStatus "Breakpoint added at line " + _TOSTR$(lineNumber)
    IDEState_RequestDraw
END SUB

SUB IDEState_AddWatch (BYVAL watchText AS STRING)
    DIM i AS LONG

    IF LEN(watchText) = 0 THEN EXIT SUB

    FOR i = 1 TO IDEState_WatchCount
        IF UCASE$(IDEState_Watches(i)) = UCASE$(watchText) THEN
            IDEState_SetStatus "Watch already exists: " + watchText
            EXIT SUB
        END IF
    NEXT

    IDEState_WatchCount = IDEState_WatchCount + 1
    IF IDEState_WatchCount > UBOUND(IDEState_Watches) THEN
        REDIM _PRESERVE IDEState_Watches(1 TO UBOUND(IDEState_Watches) + 16) AS STRING
    END IF
    IDEState_Watches(IDEState_WatchCount) = watchText
    IDEState_SetStatus "Added watch: " + watchText
    IDEState_RequestDraw
END SUB

SUB IDEState_ClearBreakpoints
    DIM i AS LONG
    FOR i = 1 TO IDEState_BreakCount
        IDEState_Breaks(i) = 0
    NEXT
    IDEState_BreakCount = 0
    IDEState_RequestDraw
END SUB

SUB IDEState_AddRecent (BYVAL filePath AS STRING)
    DIM i AS LONG
    DIM trimmed AS STRING

    trimmed = _TRIM$(filePath)
    IF LEN(trimmed) = 0 THEN EXIT SUB

    FOR i = 1 TO IDEState_RecentCount
        IF IDEState_RecentFiles(i) = trimmed THEN
            ' Move to front
            DIM j AS LONG
            FOR j = i TO 2 STEP -1
                IDEState_RecentFiles(j) = IDEState_RecentFiles(j - 1)
            NEXT
            IDEState_RecentFiles(1) = trimmed
            EXIT SUB
        END IF
    NEXT

    IF IDEState_RecentCount < IDESTATE_MAX_RECENT THEN IDEState_RecentCount = IDEState_RecentCount + 1

    FOR i = IDEState_RecentCount TO 2 STEP -1
        IDEState_RecentFiles(i) = IDEState_RecentFiles(i - 1)
    NEXT
    IDEState_RecentFiles(1) = trimmed
END SUB

SUB IDEState_LoadRecent
    DIM filePath AS STRING
    DIM fh AS LONG
    DIM lineText AS STRING

    filePath = IDESettings_FilePath("recent.bin")
    IF NOT _FILEEXISTS(filePath) THEN EXIT SUB

    fh = FREEFILE
    OPEN filePath FOR INPUT AS #fh

    IDEState_RecentCount = 0
    DO WHILE NOT EOF(fh) _ANDALSO IDEState_RecentCount < IDESTATE_MAX_RECENT
        LINE INPUT #fh, lineText
        lineText = _TRIM$(lineText)
        IF LEN(lineText) > 0 THEN
            IDEState_RecentCount = IDEState_RecentCount + 1
            IDEState_RecentFiles(IDEState_RecentCount) = lineText
        END IF
    LOOP
    CLOSE #fh
END SUB

SUB IDEState_SaveRecent
    DIM filePath AS STRING
    DIM fh AS LONG
    DIM i AS LONG

    filePath = IDESettings_FilePath("recent.bin")
    IF NOT _DIREXISTS(IDESettings_Folder) THEN EXIT SUB

    fh = FREEFILE
    OPEN filePath FOR OUTPUT AS #fh

    FOR i = 1 TO IDEState_RecentCount
        PRINT #fh, IDEState_RecentFiles(i)
    NEXT
    CLOSE #fh
END SUB

SUB IDEState_RemoveRecentAt (BYVAL index AS LONG)
    DIM i AS LONG

    IF index < 1 _ORELSE index > IDEState_RecentCount THEN EXIT SUB

    FOR i = index TO IDEState_RecentCount - 1
        IDEState_RecentFiles(i) = IDEState_RecentFiles(i + 1)
    NEXT

    IF IDEState_RecentCount > 0 THEN
        IDEState_RecentFiles(IDEState_RecentCount) = ""
        IDEState_RecentCount = IDEState_RecentCount - 1
    END IF

    IDEState_RequestDraw
END SUB

SUB IDEState_ClearRecent
    DIM i AS LONG

    FOR i = 1 TO IDESTATE_MAX_RECENT
        IDEState_RecentFiles(i) = ""
    NEXT
    IDEState_RecentCount = 0

    IDEState_RequestDraw
END SUB

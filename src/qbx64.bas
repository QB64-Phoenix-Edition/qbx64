' QBX64 IDE
' Copyright (c) 2026 Samuel Gomes

$RESIZE:ON
$SCREENHIDE
_DEFINE A-Z AS LONG
OPTION _EXPLICIT
'$STATIC
OPTION BASE 1

'$INCLUDE:'compiler/qbc_api.bi'
'$INCLUDE:'ide/ide_cli.bi'
'$INCLUDE:'ide/ide_tui.bi'
'$INCLUDE:'ide/ide_shortcut.bi'
'$INCLUDE:'ide/ide_state.bi'
'$INCLUDE:'ide/ide_buffer.bi'
'$INCLUDE:'ide/ide_dialog.bi'
'$INCLUDE:'ide/ide_menubar.bi'
'$INCLUDE:'ide/ide_help.bi'
'$INCLUDE:'ide/ide_back.bi'
'$INCLUDE:'ide/ide_render.bi'
'$INCLUDE:'ide/ide_wm.bi'
'$INCLUDE:'ide/ide_input.bi'
'$INCLUDE:'ide/ide_main.bi'
'$INCLUDE:'ide/ide_util.bi'

' Entry point for the QBX64 IDE
CLI_Parse
CLI_NormalizePaths

_LOGINFO "QBX64 version " + QBX64_GetVersionInfo(0) + " " + _OS$

IDE_Start CLI_GetInitialFile

SYSTEM

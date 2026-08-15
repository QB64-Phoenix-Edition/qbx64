$CONSOLE:ONLY
DIM r AS LONG
DIM c AS _UNSIGNED LONG
DIM s AS STRING

BEEP

r = _MESSAGEBOX("Title", "Message", "yesnocancel", "question", 1)

_MESSAGEBOX "Alert", "Something happened!", "warning"

s = _INPUTBOX$("Input", "Prompt", "default")

s = _SAVEFILEDIALOG$("Save", "default.bas", "*.bas|*.bi", "QB files")

s = _OPENFILEDIALOG$("Open", "", "*.bas|*.bi", "QB files", -1)

s = _SELECTFOLDERDIALOG$("Folder", "/tmp")

c = _COLORCHOOSERDIALOG("Color", _RGB32(0, 128, 255))

_NOTIFYPOPUP "Notify", "Done", "info"

SYSTEM

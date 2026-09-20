$CONSOLE:ONLY

IF LEN(_DIR$("home")) > 0 THEN _ECHO "PASS home" ELSE _ECHO "FAIL home"
IF LEN(_DIR$("desktop")) > 0 THEN _ECHO "PASS desktop" ELSE _ECHO "FAIL desktop"
IF LEN(_DIR$("documents")) > 0 THEN _ECHO "PASS documents" ELSE _ECHO "FAIL documents"
IF LEN(_DIR$("downloads")) > 0 THEN _ECHO "PASS downloads" ELSE _ECHO "FAIL downloads"
IF LEN(_DIR$("temp")) > 0 THEN _ECHO "PASS temp" ELSE _ECHO "FAIL temp"
IF RIGHT$(_DIR$("home"), 1) = "/" OR RIGHT$(_DIR$("home"), 1) = "\" THEN _ECHO "PASS separator" ELSE _ECHO "FAIL separator"

SYSTEM

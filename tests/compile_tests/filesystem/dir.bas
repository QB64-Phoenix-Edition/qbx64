$CONSOLE:ONLY

IF LEN(_DIR$("home")) > 0 THEN PRINT "PASS home" ELSE PRINT "FAIL home"
IF LEN(_DIR$("desktop")) > 0 THEN PRINT "PASS desktop" ELSE PRINT "FAIL desktop"
IF LEN(_DIR$("documents")) > 0 THEN PRINT "PASS documents" ELSE PRINT "FAIL documents"
IF LEN(_DIR$("downloads")) > 0 THEN PRINT "PASS downloads" ELSE PRINT "FAIL downloads"
IF LEN(_DIR$("temp")) > 0 THEN PRINT "PASS temp" ELSE PRINT "FAIL temp"
IF RIGHT$(_DIR$("home"), 1) = "/" OR RIGHT$(_DIR$("home"), 1) = "\" THEN PRINT "PASS separator" ELSE PRINT "FAIL separator"

SYSTEM

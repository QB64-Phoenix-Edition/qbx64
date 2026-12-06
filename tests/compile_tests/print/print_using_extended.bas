$CONSOLE:ONLY
OPTION _EXPLICIT

_ECHO USING "$$##.##"; 12.5
_ECHO USING "**###"; 42
_ECHO USING "**$###.##"; 12.34
_ECHO USING "+#.##"; 5; -5
_ECHO USING "##+"; 7; -7
_ECHO USING "##-"; 7; -7
_ECHO USING "#,###.##"; 1234.56
_ECHO USING "\   \"; "ABCDEF"
_ECHO USING "##"; 1234
_ECHO USING "VAL-##"; 7
_ECHO USING "##.###^^^^"; 123.45
SYSTEM

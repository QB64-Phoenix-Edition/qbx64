$CONSOLE:ONLY
$LET COPIED_VERSION = VERSION
$IF VERSION < 4.7.0 THEN
    $ERROR 'version should be at least 4.7.0'
$END IF
$IF VERSION = COPIED_VERSION THEN
    _ECHO "exact version match"
$END IF
$IF VERSION <= COPIED_VERSION THEN
    _ECHO "version le match"
$END IF
$IF VERSION >= COPIED_VERSION THEN
    _ECHO "version ge match"
$END IF
$IF VERSION < 5.0.0 THEN
    _ECHO "version less than 5.0.0"
$END IF
$IF VERSION > 1.2.34 THEN
    _ECHO "version greater than 1.2.34"
$END IF
$IF _QBX64_ THEN
    _ECHO "qbx64 preset"
$END IF
$LET USER_VER = 3.14.1
$IF USER_VER > 3.9.0 THEN
    _ECHO "user_ver higher"
$ELSE
    _ECHO "user_ver lower"
$END IF
$LET STR_A = 'apple'
$LET STR_B = 'banana'
$IF STR_A < STR_B THEN
    _ECHO "string compare ok"
$END IF
$LET MY_NUM = 20
$IF MY_NUM <= 24 THEN
    _ECHO "int compare ok"
$END IF
$IF MY_CUSTOM_FLAG = UNDEFINED THEN
    _ECHO "custom flag undefined"
$END IF
$LET MY_CUSTOM_FLAG = 1
$IF MY_CUSTOM_FLAG = DEFINED THEN
    _ECHO "custom flag defined"
$END IF
$IF UNDEFINED(FUNC_FLAG) THEN
    _ECHO "func undefined ok"
$END IF
$LET FUNC_FLAG = 99
$IF DEFINED(FUNC_FLAG) THEN
    _ECHO "func defined ok"
$END IF
$IF NOT UNDEFINED(FUNC_FLAG) THEN
    _ECHO "not undefined ok"
$END IF
$IF COPIED_VERSION <> (VERSION + '.0') OR 1.2 <> v1.02.0 OR 3.100000000000000000000.0 < 3.9.0 THEN
    $ERROR Expected a numeric version comparison
$END IF
$IF '001' = '1' OR '3.14.1' > '3.9.0' OR 'v1.2' = '1.2' THEN
    $ERROR Quoted text should use text comparison
$END IF
SYSTEM

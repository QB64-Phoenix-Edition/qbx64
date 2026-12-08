'--- Sets _ASSERTS_ to TRUE
$ASSERTS
'--- Sets _ASSERTS_ and _ASSERTS_CONSOLE_ to TRUE and requests _CONSOLE_ mode 1
$ASSERTS:CONSOLE
'--- this will set _CONSOLE_ = 1
$CONSOLE
'--- this will set/override to _CONSOLE_ = 2
$CONSOLE:ONLY
'--- Sets _DEBUG_ to TRUE
$DEBUG
'--- Sets _SOCKETS_ to TRUE after an active socket call
DIM h AS LONG
h = _OPENCLIENT("http:")
'--- Sets _EXPLICIT_ and _EXPLICITARRAY_ to TRUE
OPTION _EXPLICIT
'--- Sets _EXPLICITARRAY_ to TRUE
OPTION _EXPLICITARRAY

'======================================
$IF _CONSOLE_ = 1 THEN
    _DEST _CONSOLE
$END IF
'======================================
$IF _EXPLICIT_ THEN
    PRINT "OPTION _EXPLICIT active. (Implies _EXPLICITARRAY)"
$ELSE
    PRINT "OPTION _EXPLICIT inactive."
$END IF
'======================================
$IF _EXPLICITARRAY_ THEN
    PRINT "OPTION _EXPLICITARRAY active."
$ELSE
    PRINT "OPTION _EXPLICITARRAY inactive."
$END IF
'======================================
$IF _ASSERTS_ THEN
    PRINT "$ASSERTS active."
$ELSE
    PRINT "$ASSERTS inactive."
$END IF
'======================================
$IF _CONSOLE_ THEN
    _DEST _CONSOLE
    PRINT "$CONSOLE active ";
    $IF _CONSOLE_ = 1 THEN
        PRINT "(w/o ONLY option)."
    $ELSEIF _CONSOLE_ = 2 THEN
        PRINT "(with ONLY option)."
    $END IF
$ELSE
    PRINT "$CONSOLE inactive."
$END IF
'======================================
$IF _DEBUG_ THEN
    PRINT "$DEBUG active."
$ELSE
    PRINT "$DEBUG inactive."
$END IF
'======================================
$IF _SOCKETS_ THEN
    PRINT "DEPENDENCY_SOCKETS active."
$ELSE
    PRINT "DEPENDENCY_SOCKETS inactive."
$END IF
'======================================

SYSTEM


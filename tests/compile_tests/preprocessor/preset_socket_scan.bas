$CONSOLE:ONLY
$IF _SOCKETS_ <> FALSE OR UNDEFINED(_SOCKETS_) THEN
    $ERROR The socket flag should start defined and false
$END IF

$DEBUG
DIM socketText AS STRING
socketText = "_OPENHOST("
DIM ignored AS LONG ' _OPENCLIENT(
REM _OPENHOST(
REM _
ignored = _OPENHOST("TCP/IP:0")
DATA _OPENCLIENT(
$IF FALSE THEN
    ignored = _OPENHOST("TCP/IP:0")
$END IF
$IF _SOCKETS_ <> FALSE THEN
    $ERROR Only a socket call in active BASIC source should set the flag
$END IF

'$INCLUDE: 'preset_socket_scan.bi'
$IF _SOCKETS_ <> TRUE THEN
    $ERROR A continued socket call in an include should set the flag
$END IF
_ECHO "ok"
SYSTEM

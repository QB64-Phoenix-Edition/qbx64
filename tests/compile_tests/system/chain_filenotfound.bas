ON ERROR GOTO ErrHandler
CHAIN "nonexistent_module_xyz_12345.exe"
_ECHO "SHOULD NOT REACH"
SYSTEM

ErrHandler:
_ECHO "CAUGHT ERROR: "; ERR
SYSTEM

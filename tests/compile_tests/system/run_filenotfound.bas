ON ERROR GOTO ErrHandler
RUN "nonexistent_program_xyz_12345.exe"
_ECHO "SHOULD NOT REACH"
SYSTEM

ErrHandler:
_ECHO "CAUGHT ERROR: "; ERR
SYSTEM

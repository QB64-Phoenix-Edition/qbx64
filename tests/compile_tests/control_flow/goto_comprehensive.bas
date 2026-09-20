$CONSOLE:ONLY

_ECHO "Testing comprehensive GOTO functionality"
choice% = 2
x% = 8

REM Test simple GOTO
IF x% > 7 GOTO test_on

_ECHO "This should be skipped"
GOTO end_test

test_on:
_ECHO "Reached test_on label"

REM Test ON...GOTO
ON choice% GOTO opt1, opt2, opt3, opt_error

_ECHO "This should be skipped"
GOTO end_test

opt1:
_ECHO "Option 1 selected"
GOTO end_test

opt2:
_ECHO "Option 2 selected"
GOTO end_test

opt3:
_ECHO "Option 3 selected"
GOTO end_test

opt_error:
_ECHO "Invalid option"

end_test:
_ECHO "Test complete"

SYSTEM

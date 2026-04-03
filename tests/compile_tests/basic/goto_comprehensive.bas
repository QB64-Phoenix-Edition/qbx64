$CONSOLE:ONLY

PRINT "Testing comprehensive GOTO functionality"
choice% = 2
x% = 8

REM Test simple GOTO
IF x% > 7 GOTO test_on

PRINT "This should be skipped"
GOTO end_test

test_on:
PRINT "Reached test_on label"

REM Test ON...GOTO
ON choice% GOTO opt1, opt2, opt3, opt_error

PRINT "This should be skipped"
GOTO end_test

opt1:
PRINT "Option 1 selected"
GOTO end_test

opt2:
PRINT "Option 2 selected"
GOTO end_test

opt3:
PRINT "Option 3 selected"
GOTO end_test

opt_error:
PRINT "Invalid option"

end_test:
PRINT "Test complete"

SYSTEM

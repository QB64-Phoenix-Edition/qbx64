$CONSOLE:ONLY
OPTION _EXPLICIT

' Test variable name longer than 40 characters (54 chars)
DIM veryLongVariableNameThatIsLongerThanFortyCharacters AS INTEGER
veryLongVariableNameThatIsLongerThanFortyCharacters = 12345
_ECHO veryLongVariableNameThatIsLongerThanFortyCharacters

' Test leading double underscores for user identifiers
DIM __myVariable AS LONG
__myVariable = 999
_ECHO __myVariable

' Test leading triple underscores for user identifiers
DIM ___anotherVariable AS STRING
___anotherVariable = "triple"
_ECHO ___anotherVariable

' Test SUB name longer than 40 characters (51 chars)
CALL aVeryDescriptiveSubroutineNameThatIsAlsoQuiteLong(42)

' Test FUNCTION name longer than 40 characters (49 chars)
_ECHO aVeryDescriptiveFunctionNameThatIsAlsoQuiteLong%()

SYSTEM 0

SUB aVeryDescriptiveSubroutineNameThatIsAlsoQuiteLong (BYVAL x AS INTEGER)
    _ECHO "sub param="; x
END SUB

FUNCTION aVeryDescriptiveFunctionNameThatIsAlsoQuiteLong% ()
    aVeryDescriptiveFunctionNameThatIsAlsoQuiteLong% = 777
END FUNCTION

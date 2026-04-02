$INCLUDEONCE

DECLARE LIBRARY "qbc_api"
    FUNCTION QBC_Initialize% ()
    SUB QBC_Shutdown ()
    FUNCTION QBC_GetHelpText& (driverName AS STRING, extraOptions AS STRING, outBuffer AS STRING, BYVAL outBufferMax AS LONG)
    FUNCTION QBC_GetVersion& (outBuffer AS STRING, BYVAL outBufferMax AS LONG, majorOut AS LONG, minorOut AS LONG, revisionOut AS LONG)
    FUNCTION QBC_CheckSyntax% (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION QBC_Format% (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_CompileFile% (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_CompileFileEx% (inputPath AS STRING, BYVAL inputPathLen AS LONG, outputPath AS STRING, BYVAL outputPathLen AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_Complete% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_Hover% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE

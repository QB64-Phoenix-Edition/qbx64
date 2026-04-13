' QBX64 Compiler
' Copyright (c) 2026 Samuel Gomes

$INCLUDEONCE

CONST QBC_SOURCEFORMAT_PLAINTEXT = 0
CONST QBC_SOURCEFORMAT_TOKENIZED = 1
CONST QBC_SOURCEFORMAT_TOKENIZEDPROTECTED = 2
CONST QBC_SOURCEFORMAT_QUICKBINARY = 3

DECLARE LIBRARY "qbc_api"
    FUNCTION QBC_Initialize% ()
    SUB QBC_Shutdown ()
    FUNCTION QBC_IsKeyword& (word AS STRING, BYVAL wordLen AS LONG)
    FUNCTION QBC_GetHelpText& (driverName AS STRING, extraOptions AS STRING, outBuffer AS STRING, BYVAL outBufferMax AS LONG)
    FUNCTION QBC_GetVersion& (outBuffer AS STRING, BYVAL outBufferMax AS _UNSIGNED LONG, majorOut AS _UNSIGNED LONG, minorOut AS _UNSIGNED LONG, revisionOut AS _UNSIGNED LONG)
    FUNCTION QBC_CheckSyntax% (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION QBC_Format% (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_ShouldFormat% (source AS STRING, BYVAL sourceLen AS LONG)
    FUNCTION QBC_CompileFile% (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_CompileFileEx% (inputPath AS STRING, BYVAL inputPathLen AS LONG, outputPath AS STRING, BYVAL outputPathLen AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_ReadSourceFile% (inputPath AS STRING, outText AS STRING, BYVAL outMax AS LONG, formatOut AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_ReadSourceFileEx% (inputPath AS STRING, BYVAL inputPathLen AS LONG, outText AS STRING, BYVAL outMax AS LONG, formatOut AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_Complete% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_Hover% (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE

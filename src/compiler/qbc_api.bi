' QBX64 Compiler
' Copyright (c) 2026 Samuel Gomes

$INCLUDEONCE

CONST QBC_SOURCEFORMAT_PLAINTEXT = 0
CONST QBC_SOURCEFORMAT_TOKENIZED = 1
CONST QBC_SOURCEFORMAT_QUICKBINARY = 2

DECLARE LIBRARY "qbc_api"
    FUNCTION QBC_Initialize& ALIAS "QBC::Initialize" ()
    SUB QBC_Shutdown ALIAS "QBC::Shutdown" ()
    FUNCTION QBC_IsKeyword& ALIAS "QBC::IsKeyword" (word AS STRING, BYVAL wordLen AS LONG)
    FUNCTION QBC_GetVersion& ALIAS "QBC::GetVersion" (outBuffer AS STRING, BYVAL outBufferMax AS _UNSIGNED LONG, majorOut AS _UNSIGNED LONG, minorOut AS _UNSIGNED LONG, revisionOut AS _UNSIGNED LONG)
    FUNCTION QBC_CheckSyntax& ALIAS "QBC::CheckSyntax" (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION QBC_Format& ALIAS "QBC::Format" (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_ShouldFormat& ALIAS "QBC::ShouldFormat" (source AS STRING, BYVAL sourceLen AS LONG)
    FUNCTION QBC_CompileFile& ALIAS "QBC::CompileFile" (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_CompileFileEx& ALIAS "QBC::CompileFileEx" (inputPath AS STRING, BYVAL inputPathLen AS LONG, outputPath AS STRING, BYVAL outputPathLen AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_CompileFilesEx& ALIAS "QBC::CompileFilesEx" (inputPaths AS STRING, BYVAL inputPathsLen AS LONG, outputPath AS STRING, BYVAL outputPathLen AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_ReadSourceFile& ALIAS "QBC::ReadSourceFile" (inputPath AS STRING, outText AS STRING, BYVAL outMax AS LONG, formatOut AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_ReadSourceFileEx& ALIAS "QBC::ReadSourceFileEx" (inputPath AS STRING, BYVAL inputPathLen AS LONG, outText AS STRING, BYVAL outMax AS LONG, formatOut AS LONG, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_Complete& ALIAS "QBC::Complete" (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_Hover& ALIAS "QBC::Hover" (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE

$INCLUDEONCE

'$INCLUDE:'cli.bi'
'$INCLUDE:'version.bi'
'$INCLUDE:'preprocessor.bi'
'$INCLUDE:'lexer.bi'
'$INCLUDE:'parser.bi'
'$INCLUDE:'codegen_cpp.bi'

' Compiler pseudo-namespace

SUB Compiler_BuildBinary
    Logger_Info "Building binary..."

    DIM outExe AS STRING
    IF LEN(CLI_OutputFile) > 0 THEN
        outExe = CLI_OutputFile
    ELSE
        ' Default output name (remove extension from sourceFile)
        ' For now just "a.out" or "test"
        outExe = "a.out"
    END IF

    DIM cmd AS STRING
    ' We use the Makefile to build the final binary
    ' qbx.cpp includes our generated files in internal/temp

    cmd = "make -j22 OS=lnx EXE=" + _CHR_QUOTE + outExe + _CHR_QUOTE

    Logger_Info "Executing: " + cmd

    DIM result AS LONG: result = SHELL(cmd)
    IF result <> 0 THEN
        Logger_Error "C++ compilation failed with code" + STR$(result)
        SYSTEM 1
    END IF
END SUB

SUB Compiler_Start (sourceFile AS STRING)
    Logger_Info "Compiler_Start: " + sourceFile

    ' Check if file exists
    IF _FILEEXISTS(sourceFile) = 0 THEN
        Logger_Error "Source file not found: " + sourceFile
        SYSTEM 1
    END IF

    ' 1. Preprocess
    Logger_Info "Preprocessing..."
    Preprocessor_Reset
    Preprocessor_Process sourceFile
    DIM detectedColorSet AS LONG: detectedColorSet = __Preprocessor_ColorSet
    Preprocessor_Reset
    Preprocessor_ProcessProgram sourceFile, detectedColorSet
    Logger_Info "Preprocessed" + STR$(Preprocessor_LineCount) + " lines."

    ' 2. Lex
    Logger_Info "Lexing..."
    Lexer_Process
    Logger_Info "Lexed" + STR$(Lexer_TokenCount) + " tokens."

    ' 3. Parse
    Logger_Info "Parsing..."
    Parser_Parse

    ' 4. Generate C++
    Logger_Info "Generating C++..."
    CodegenCpp_Process

    ' 5. Compile C++
    Compiler_BuildBinary

    Logger_Info "Compilation finished successfully."
END SUB

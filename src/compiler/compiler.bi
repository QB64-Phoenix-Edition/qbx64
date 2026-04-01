$INCLUDEONCE

'$INCLUDE:'cli.bi'
'$INCLUDE:'version.bi'
'$INCLUDE:'preprocessor.bi'
'$INCLUDE:'lexer.bi'
'$INCLUDE:'parser.bi'
'$INCLUDE:'codegen_cpp.bi'

DIM SHARED __Compiler_DependencySockets AS _BYTE
DIM SHARED __Compiler_DependencyZlib AS _BYTE

SUB __Compiler_ResetDependencies
    __Compiler_DependencySockets = _FALSE
    __Compiler_DependencyZlib = _FALSE
END SUB

FUNCTION __Compiler_IsSocketDependencyKeyword%% (keyword AS STRING)
    SELECT CASE UCASE$(keyword)
        CASE "_OPENCLIENT", "_OPENHOST", "_OPENCONNECTION", "_CONNECTED", "_CONNECTIONADDRESS", "_CONNECTIONADDRESS$", "_STATUSCODE"
            __Compiler_IsSocketDependencyKeyword = _TRUE
            EXIT FUNCTION
    END SELECT

    __Compiler_IsSocketDependencyKeyword = _FALSE
END FUNCTION

FUNCTION __Compiler_IsZlibDependencyKeyword%% (keyword AS STRING)
    SELECT CASE UCASE$(keyword)
        CASE "_DEFLATE", "_DEFLATE$", "_INFLATE", "_INFLATE$", "_BASE64ENCODE", "_BASE64ENCODE$", "_BASE64DECODE", "_BASE64DECODE$"
            __Compiler_IsZlibDependencyKeyword = _TRUE
            EXIT FUNCTION
    END SELECT

    __Compiler_IsZlibDependencyKeyword = _FALSE
END FUNCTION

SUB __Compiler_DetectDependenciesFromTokens
    DIM tokenIdx AS LONG

    FOR tokenIdx = 1 TO Lexer_TokenCount
        IF Lexer_Tokens(tokenIdx).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
            DIM keyword AS STRING: keyword = Lexer_Tokens(tokenIdx).value
            IF __Compiler_IsSocketDependencyKeyword(keyword) THEN __Compiler_DependencySockets = _TRUE
            IF __Compiler_IsZlibDependencyKeyword(keyword) THEN __Compiler_DependencyZlib = _TRUE
        END IF
    NEXT
END SUB

FUNCTION __Compiler_GetMakeDependencyFlags$
    DIM flags AS STRING

    SELECT CASE __Preprocessor_ConsoleMode
        CASE 1
            flags = flags + " DEP_CONSOLE=y"
        CASE 2
            flags = flags + " DEP_CONSOLE_ONLY=y"
    END SELECT

    IF __Compiler_DependencySockets THEN
        flags = flags + " DEP_SOCKETS=y DEP_HTTP=y"
    END IF
    IF __Compiler_DependencyZlib THEN
        flags = flags + " DEP_ZLIB=y"
    END IF

    __Compiler_GetMakeDependencyFlags = flags
END FUNCTION

FUNCTION __Compiler_GetOSDir$ ()
    DIM os AS STRING: os = UCASE$(_OS$)
    IF INSTR(os, "WIN") > 0 THEN
        __Compiler_GetOSDir = "windows"
    ELSEIF INSTR(os, "DARWIN") > 0 OR INSTR(os, "MACOS") > 0 THEN
        __Compiler_GetOSDir = "macos"
    ELSE
        __Compiler_GetOSDir = "linux"
    END IF
END FUNCTION

FUNCTION __Compiler_GetArchDir$ ()
    DIM f AS LONG: f = FREEFILE
    DIM tmpFile AS STRING: tmpFile = "arch.tmp"
    SHELL "uname -m > " + tmpFile
    OPEN tmpFile FOR INPUT AS #f
    DIM arch AS STRING: LINE INPUT #f, arch
    CLOSE #f
    KILL tmpFile
    arch = _TRIM$(UCASE$(arch))
    IF arch = "X86_64" OR arch = "AMD64" THEN
        __Compiler_GetArchDir = "x86-64"
    ELSEIF arch = "AARCH64" OR arch = "ARM64" THEN
        __Compiler_GetArchDir = "aarch64"
    ELSE
        __Compiler_GetArchDir = arch
    END IF
END FUNCTION

SUB Compiler_BuildBinary
    Logger_Info "Building binary..."

    DIM outExe AS STRING
    IF LEN(CLI_OutputFile) > 0 THEN
        outExe = CLI_OutputFile
    ELSE
        ' Default output name
        outExe = "qbx_out"
        IF INSTR(UCASE$(_OS$), "WIN") > 0 THEN outExe = outExe + ".exe"
    END IF

    DIM osDir AS STRING: osDir = __Compiler_GetOSDir
    DIM archDir AS STRING: archDir = __Compiler_GetArchDir
    DIM libDir AS STRING: libDir = _STARTDIR$ + "lib"
    DIM rtlDir AS STRING: rtlDir = libDir + "/rtl/" + archDir + "/" + osDir
    DIM raylibLibDir AS STRING: raylibLibDir = libDir + "/raylib/lib/" + archDir + "/" + osDir
    DIM raylibIncDir AS STRING: raylibIncDir = libDir + "/raylib/include"
    DIM qbxIncDir AS STRING: qbxIncDir = _STARTDIR$ + "inc"

    DIM cmd AS STRING
    IF CLI_Optimize THEN
        cmd = "g++ -std=gnu++20 -O3 -flto "
    ELSE
        cmd = "g++ -std=gnu++20 -O2 "
    END IF
    cmd = cmd + "-I" + _CHR_QUOTE + qbxIncDir + _CHR_QUOTE + " "
    cmd = cmd + "-I" + _CHR_QUOTE + libDir + "/src" + _CHR_QUOTE + " "
    cmd = cmd + _CHR_QUOTE + CodegenCpp_GeneratedFile + _CHR_QUOTE + " "
    cmd = cmd + "-L" + _CHR_QUOTE + rtlDir + _CHR_QUOTE + " -lqbx64 "
    cmd = cmd + "-L" + _CHR_QUOTE + raylibLibDir + _CHR_QUOTE + " -lraylib "

    IF osDir = "linux" THEN
        cmd = cmd + "-lGL -lm -lpthread -ldl -lrt -lX11 "
    ELSEIF osDir = "macos" THEN
        cmd = cmd + "-framework CoreVideo -framework IOKit -framework Cocoa -framework GLUT -framework OpenGL "
    ELSEIF osDir = "windows" THEN
        cmd = cmd + "-lopengl32 -lgdi32 -lwinmm "
    END IF

    cmd = cmd + "-o " + _CHR_QUOTE + outExe + _CHR_QUOTE

    Logger_Info "Executing: " + cmd

    DIM result AS LONG: result = SHELL(cmd)

    IF CLI_KeepCPP = _FALSE THEN
        IF _FILEEXISTS(CodegenCpp_GeneratedFile) THEN KILL CodegenCpp_GeneratedFile
    END IF

    IF result <> 0 THEN
        Logger_Error "C++ compilation failed with code" + STR$(result)
        SYSTEM 1
    END IF
END SUB

SUB __Compiler_ParseSource (sourceFile AS STRING)
    IF _FILEEXISTS(sourceFile) = 0 THEN
        Logger_Error "Source file not found: " + sourceFile
        SYSTEM 1
    END IF

    ' 1. Preprocess
    Logger_Info "Preprocessing..."
    __Compiler_ResetDependencies
    Preprocessor_Reset
    Preprocessor_Process sourceFile
    DIM detectedColorSet AS LONG: detectedColorSet = __Preprocessor_ColorSet

    Logger_Info "Lexing dependency prepass..."
    Lexer_Process
    __Compiler_DetectDependenciesFromTokens

    Preprocessor_Reset
    Preprocessor_SetSocketsState __Compiler_DependencySockets
    Preprocessor_ProcessProgram sourceFile, detectedColorSet
    Logger_Info "Preprocessed" + STR$(Preprocessor_LineCount) + " lines."

    ' 2. Lex
    Logger_Info "Lexing..."
    Lexer_Process
    Logger_Info "Lexed" + STR$(Lexer_TokenCount) + " tokens."

    ' 3. Parse
    Logger_Info "Parsing..."
    Parser_Parse
END SUB

SUB Compiler_CheckSyntax (sourceFile AS STRING)
    Logger_Info "Compiler_CheckSyntax: " + sourceFile
    __Compiler_ParseSource sourceFile
    Logger_Info "Syntax check finished successfully."
END SUB

SUB Compiler_Start (sourceFile AS STRING)
    Logger_Info "Compiler_Start: " + sourceFile
    __Compiler_ParseSource sourceFile

    ' 4. Generate C++
    Logger_Info "Generating C++..."
    CodegenCpp_Process

    ' 5. Compile C++
    Compiler_BuildBinary

    Logger_Info "Compilation finished successfully."
END SUB

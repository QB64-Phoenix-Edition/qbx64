$INCLUDEONCE

'$INCLUDE:'lexer.bi'
'$INCLUDE:'symbols.bi'
'$INCLUDE:'const_eval.bi'
'$INCLUDE:'call_names.bi'

' AST Node types
CONST PARSER_NODE_TYPE_UNKNOWN = 0
CONST PARSER_NODE_TYPE_PROGRAM = 1
CONST PARSER_NODE_TYPE_STATEMENT = 2
CONST PARSER_NODE_TYPE_EXPRESSION = 3
CONST PARSER_NODE_TYPE_PRINT = 4
CONST PARSER_NODE_TYPE_STRING_LITERAL = 5
CONST PARSER_NODE_TYPE_NUMBER_LITERAL = 6
CONST PARSER_NODE_TYPE_END = 7
CONST PARSER_NODE_TYPE_SYSTEM = 8
CONST PARSER_NODE_TYPE_DIM = 9
CONST PARSER_NODE_TYPE_ASSIGN = 10
CONST PARSER_NODE_TYPE_IDENTIFIER = 11
CONST PARSER_NODE_TYPE_BINARY_OP = 12
CONST PARSER_NODE_TYPE_UNARY_OP = 13
CONST PARSER_NODE_TYPE_IF = 14
CONST PARSER_NODE_TYPE_FOR = 15
CONST PARSER_NODE_TYPE_NEXT = 16
CONST PARSER_NODE_TYPE_BLOCK = 17
CONST PARSER_NODE_TYPE_CONST = 18
CONST PARSER_NODE_TYPE_FUNCTION = 19
CONST PARSER_NODE_TYPE_SUB = 20
CONST PARSER_NODE_TYPE_CALL = 21
CONST PARSER_NODE_TYPE_PARAM = 22
CONST PARSER_NODE_TYPE_ARRAY_ACCESS = 23
CONST PARSER_NODE_TYPE_RANGE = 24
CONST PARSER_NODE_TYPE_TYPE_DEF = 25
CONST PARSER_NODE_TYPE_MEMBER_ACCESS = 26
CONST PARSER_NODE_TYPE_WHILE = 27
CONST PARSER_NODE_TYPE_DO = 28
CONST PARSER_NODE_TYPE_SELECT = 29
CONST PARSER_NODE_TYPE_CASE = 30
CONST PARSER_NODE_TYPE_CASE_IS = 31
CONST PARSER_NODE_TYPE_OPEN = 32
CONST PARSER_NODE_TYPE_CLOSE = 33
CONST PARSER_NODE_TYPE_FILE_PRINT = 34
CONST PARSER_NODE_TYPE_WRITE = 35
CONST PARSER_NODE_TYPE_TYPE_LITERAL = 36
CONST PARSER_NODE_TYPE_REDIM = 37
CONST PARSER_NODE_TYPE_PRINT_USING = 38
CONST PARSER_NODE_TYPE_REDIM_PRESERVE = 39
CONST PARSER_NODE_TYPE_FILE_PRINT_USING = 40
CONST PARSER_NODE_TYPE_EXIT = 41
CONST PARSER_NODE_TYPE_GET = 42
CONST PARSER_NODE_TYPE_INPUT = 43
CONST PARSER_NODE_TYPE_LABEL = 44
CONST PARSER_NODE_TYPE_GOTO = 45
CONST PARSER_NODE_TYPE_GOSUB = 46
CONST PARSER_NODE_TYPE_RETURN = 47
CONST PARSER_NODE_TYPE_RESTORE = 48
CONST PARSER_NODE_TYPE_READ = 49
CONST PARSER_NODE_TYPE_DATA = 50
CONST PARSER_NODE_TYPE_DATA_FIELD = 51

TYPE Parser_Node
    nodeType AS LONG
    value AS STRING
    rawValue AS STRING
    firstChild AS LONG
    nextSibling AS LONG
    fileName AS STRING
    lineNumber AS LONG
END TYPE

REDIM SHARED Parser_Nodes(0 TO 0) AS Parser_Node
DIM SHARED Parser_NodeCount AS LONG

DIM SHARED __Parser_CurrentToken AS LONG
DIM SHARED __Parser_LastUDTName AS STRING
DIM SHARED __Parser_LastFixedStringLength AS LONG
DIM SHARED __Parser_LastBitLength AS LONG
DIM SHARED __Parser_LastTypeStartToken AS LONG
DIM SHARED __Parser_LastTypeHadAs AS _BYTE
DIM SHARED __Parser_CurrentProcedure AS STRING
DIM SHARED __Parser_CurrentProcedureNodeType AS LONG
DIM SHARED __Parser_ArrayBase AS LONG
DIM SHARED __Parser_OptionExplicit AS _BYTE
DIM SHARED __Parser_OptionExplicitArray AS _BYTE
REDIM SHARED __Parser_DefaultTypeByLetter(__ASCII_UPPER_A TO __ASCII_UPPER_Z) AS LONG
REDIM SHARED __Parser_KnownProcedureNames(0 TO 0) AS STRING
DIM SHARED __Parser_KnownProcedureCount AS LONG
REDIM SHARED __Parser_LoopKinds(0 TO 0) AS STRING
DIM SHARED __Parser_LoopDepth AS LONG
REDIM SHARED __Parser_PendingImplicitDecls(0 TO 0) AS LONG
DIM SHARED __Parser_PendingImplicitDeclCount AS LONG
REDIM SHARED __Parser_PendingImplicitSavedCounts(0 TO 64) AS LONG
REDIM SHARED __Parser_PendingImplicitSavedNodes(0 TO 64, 0 TO 255) AS LONG
DIM SHARED __Parser_PendingImplicitSaveDepth AS LONG
DIM SHARED __Parser_StopAtElseDepth AS LONG
REDIM SHARED __Parser_LabelNames(0 TO 0) AS STRING
REDIM SHARED __Parser_LabelScopes(0 TO 0) AS STRING
DIM SHARED __Parser_LabelCount AS LONG
REDIM SHARED __Parser_LabelRefNames(0 TO 0) AS STRING
REDIM SHARED __Parser_LabelRefScopes(0 TO 0) AS STRING
REDIM SHARED __Parser_LabelRefTokens(0 TO 0) AS LONG
DIM SHARED __Parser_LabelRefCount AS LONG

' DATA/READ/RESTORE label references are global (not procedure-scoped)
REDIM SHARED __Parser_DataLabelDefNames(0 TO 0) AS STRING
REDIM SHARED __Parser_DataLabelDefTokens(0 TO 0) AS LONG
DIM SHARED __Parser_DataLabelDefCount AS LONG
REDIM SHARED __Parser_DataLabelRefNames(0 TO 0) AS STRING
REDIM SHARED __Parser_DataLabelRefTokens(0 TO 0) AS LONG
DIM SHARED __Parser_DataLabelRefCount AS LONG

DIM SHARED __Parser_GosubIdCounter AS LONG

SUB Parser_Reset
    DIM letterCode AS LONG
    Parser_NodeCount = 0
    REDIM Parser_Nodes(0 TO 1000) AS Parser_Node
    __Parser_ArrayBase = 0
    __Parser_LastBitLength = 0
    __Parser_LastTypeStartToken = 0
    __Parser_LastTypeHadAs = _FALSE
    __Parser_CurrentProcedure = ""
    __Parser_CurrentProcedureNodeType = 0
    __Parser_OptionExplicit = _FALSE
    __Parser_OptionExplicitArray = _FALSE
    __Parser_KnownProcedureCount = 0
    REDIM __Parser_KnownProcedureNames(0 TO 32) AS STRING
    __Parser_LoopDepth = 0
    REDIM __Parser_LoopKinds(0 TO 16) AS STRING
    __Parser_PendingImplicitDeclCount = 0
    REDIM __Parser_PendingImplicitDecls(0 TO 32) AS LONG
    __Parser_PendingImplicitSaveDepth = 0
    __Parser_StopAtElseDepth = 0
    __Parser_LabelCount = 0
    REDIM __Parser_LabelNames(0 TO 32) AS STRING
    REDIM __Parser_LabelScopes(0 TO 32) AS STRING
    __Parser_LabelRefCount = 0
    REDIM __Parser_LabelRefNames(0 TO 32) AS STRING
    REDIM __Parser_LabelRefScopes(0 TO 32) AS STRING
    REDIM __Parser_LabelRefTokens(0 TO 32) AS LONG

    __Parser_DataLabelDefCount = 0
    REDIM __Parser_DataLabelDefNames(0 TO 32) AS STRING
    REDIM __Parser_DataLabelDefTokens(0 TO 32) AS LONG
    __Parser_DataLabelRefCount = 0
    REDIM __Parser_DataLabelRefNames(0 TO 32) AS STRING
    REDIM __Parser_DataLabelRefTokens(0 TO 32) AS LONG

    __Parser_GosubIdCounter = 0
    FOR letterCode = __ASCII_UPPER_A TO __ASCII_UPPER_Z
        __Parser_DefaultTypeByLetter(letterCode) = SYMBOLS_TYPE_SINGLE
    NEXT
END SUB

SUB __Parser_PushLoopContext (loopKind AS STRING)
    __Parser_LoopDepth = __Parser_LoopDepth + 1
    IF __Parser_LoopDepth > UBOUND(__Parser_LoopKinds) THEN
        REDIM _PRESERVE __Parser_LoopKinds(0 TO UBOUND(__Parser_LoopKinds) + 16) AS STRING
    END IF
    __Parser_LoopKinds(__Parser_LoopDepth) = loopKind
END SUB

SUB __Parser_PopLoopContext
    IF __Parser_LoopDepth = 0 THEN EXIT SUB
    __Parser_LoopKinds(__Parser_LoopDepth) = ""
    __Parser_LoopDepth = __Parser_LoopDepth - 1
END SUB

FUNCTION __Parser_HasLoopContext%% (loopKind AS STRING)
    DIM loopIdx AS LONG
    FOR loopIdx = __Parser_LoopDepth TO 1 STEP -1
        IF __Parser_LoopKinds(loopIdx) = loopKind THEN
            __Parser_HasLoopContext = _TRUE
            EXIT FUNCTION
        END IF
    NEXT
    __Parser_HasLoopContext = _FALSE
END FUNCTION

FUNCTION __Parser_GetLabelScope$ ()
    IF LEN(__Parser_CurrentProcedure) > 0 THEN
        __Parser_GetLabelScope = UCASE$(__Parser_CurrentProcedure)
    ELSE
        __Parser_GetLabelScope = "__MAIN"
    END IF
END FUNCTION

FUNCTION __Parser_IsNumericLabelText%% (labelText AS STRING)
    DIM i AS LONG
    IF LEN(labelText) = 0 THEN EXIT FUNCTION

    FOR i = 1 TO LEN(labelText)
        IF NOT __Lexer_IsDigit(ASC(labelText, i)) THEN EXIT FUNCTION
    NEXT

    __Parser_IsNumericLabelText = _TRUE
END FUNCTION

FUNCTION __Parser_IsLabelToken%% (tokenIdx AS LONG)
    IF tokenIdx < 1 _ORELSE tokenIdx > Lexer_TokenCount THEN EXIT FUNCTION

    SELECT CASE Lexer_Tokens(tokenIdx).tokenType
        CASE LEXER_TOKEN_TYPE_IDENTIFIER
            __Parser_IsLabelToken = __Parser_IsValidIdentifierName(Lexer_Tokens(tokenIdx).value, Lexer_Tokens(tokenIdx).fileName)
        CASE LEXER_TOKEN_TYPE_NUMBER_LITERAL
            __Parser_IsLabelToken = __Parser_IsNumericLabelText(Lexer_Tokens(tokenIdx).value)
        CASE ELSE
            __Parser_IsLabelToken = _FALSE
    END SELECT
END FUNCTION

FUNCTION __Parser_NormalizeLabelName$ (tokenIdx AS LONG)
    IF NOT __Parser_IsLabelToken(tokenIdx) THEN EXIT FUNCTION

    IF Lexer_Tokens(tokenIdx).tokenType = LEXER_TOKEN_TYPE_IDENTIFIER THEN
        __Parser_NormalizeLabelName = UCASE$(__Symbols_EncodeDots(__Symbols_StripSuffix(Lexer_Tokens(tokenIdx).value)))
    ELSE
        __Parser_NormalizeLabelName = Lexer_Tokens(tokenIdx).value
    END IF
END FUNCTION

SUB __Parser_RecordLabelDefinition (labelName AS STRING, tokenIdx AS LONG)
    DIM labelScope AS STRING: labelScope = __Parser_GetLabelScope
    DIM i AS LONG

    FOR i = 1 TO __Parser_LabelCount
        IF __Parser_LabelScopes(i) = labelScope _ANDALSO __Parser_LabelNames(i) = labelName THEN
            __Parser_ReportError "Duplicate label", tokenIdx
        END IF
    NEXT

    __Parser_LabelCount = __Parser_LabelCount + 1
    IF __Parser_LabelCount > UBOUND(__Parser_LabelNames) THEN
        REDIM _PRESERVE __Parser_LabelNames(0 TO UBOUND(__Parser_LabelNames) + 32) AS STRING
        REDIM _PRESERVE __Parser_LabelScopes(0 TO UBOUND(__Parser_LabelScopes) + 32) AS STRING
    END IF

    __Parser_LabelNames(__Parser_LabelCount) = labelName
    __Parser_LabelScopes(__Parser_LabelCount) = labelScope
END SUB

SUB __Parser_RecordDataLabelDefinition (labelName AS STRING, tokenIdx AS LONG)
    __Parser_DataLabelDefCount = __Parser_DataLabelDefCount + 1
    IF __Parser_DataLabelDefCount > UBOUND(__Parser_DataLabelDefNames) THEN
        REDIM _PRESERVE __Parser_DataLabelDefNames(0 TO UBOUND(__Parser_DataLabelDefNames) + 32) AS STRING
        REDIM _PRESERVE __Parser_DataLabelDefTokens(0 TO UBOUND(__Parser_DataLabelDefTokens) + 32) AS LONG
    END IF

    __Parser_DataLabelDefNames(__Parser_DataLabelDefCount) = labelName
    __Parser_DataLabelDefTokens(__Parser_DataLabelDefCount) = tokenIdx
END SUB

SUB __Parser_RecordDataLabelReference (labelName AS STRING, tokenIdx AS LONG)
    __Parser_DataLabelRefCount = __Parser_DataLabelRefCount + 1
    IF __Parser_DataLabelRefCount > UBOUND(__Parser_DataLabelRefNames) THEN
        REDIM _PRESERVE __Parser_DataLabelRefNames(0 TO UBOUND(__Parser_DataLabelRefNames) + 32) AS STRING
        REDIM _PRESERVE __Parser_DataLabelRefTokens(0 TO UBOUND(__Parser_DataLabelRefTokens) + 32) AS LONG
    END IF

    __Parser_DataLabelRefNames(__Parser_DataLabelRefCount) = labelName
    __Parser_DataLabelRefTokens(__Parser_DataLabelRefCount) = tokenIdx
END SUB

SUB __Parser_ValidateDataLabelReferences
    DIM refIdx AS LONG
    DIM defIdx AS LONG

    FOR refIdx = 1 TO __Parser_DataLabelRefCount
        DIM matchCount AS LONG
        FOR defIdx = 1 TO __Parser_DataLabelDefCount
            IF __Parser_DataLabelRefNames(refIdx) = __Parser_DataLabelDefNames(defIdx) THEN
                matchCount = matchCount + 1
            END IF
        NEXT

        IF matchCount = 0 THEN
            __Parser_ReportError "Label '" + __Parser_DataLabelRefNames(refIdx) + "' not defined", __Parser_DataLabelRefTokens(refIdx)
        ELSEIF matchCount > 1 THEN
            __Parser_ReportError "Ambiguous DATA label", __Parser_DataLabelRefTokens(refIdx)
        END IF
    NEXT
END SUB

SUB __Parser_RecordLabelReference (labelName AS STRING, tokenIdx AS LONG)
    __Parser_LabelRefCount = __Parser_LabelRefCount + 1
    IF __Parser_LabelRefCount > UBOUND(__Parser_LabelRefNames) THEN
        REDIM _PRESERVE __Parser_LabelRefNames(0 TO UBOUND(__Parser_LabelRefNames) + 32) AS STRING
        REDIM _PRESERVE __Parser_LabelRefScopes(0 TO UBOUND(__Parser_LabelRefScopes) + 32) AS STRING
        REDIM _PRESERVE __Parser_LabelRefTokens(0 TO UBOUND(__Parser_LabelRefTokens) + 32) AS LONG
    END IF

    __Parser_LabelRefNames(__Parser_LabelRefCount) = labelName
    __Parser_LabelRefScopes(__Parser_LabelRefCount) = __Parser_GetLabelScope
    __Parser_LabelRefTokens(__Parser_LabelRefCount) = tokenIdx
END SUB

SUB __Parser_RecordMainLabelReference (labelName AS STRING, tokenIdx AS LONG)
    __Parser_LabelRefCount = __Parser_LabelRefCount + 1
    IF __Parser_LabelRefCount > UBOUND(__Parser_LabelRefNames) THEN
        REDIM _PRESERVE __Parser_LabelRefNames(0 TO UBOUND(__Parser_LabelRefNames) + 32) AS STRING
        REDIM _PRESERVE __Parser_LabelRefScopes(0 TO UBOUND(__Parser_LabelRefScopes) + 32) AS STRING
        REDIM _PRESERVE __Parser_LabelRefTokens(0 TO UBOUND(__Parser_LabelRefTokens) + 32) AS LONG
    END IF

    __Parser_LabelRefNames(__Parser_LabelRefCount) = labelName
    __Parser_LabelRefScopes(__Parser_LabelRefCount) = "__MAIN"
    __Parser_LabelRefTokens(__Parser_LabelRefCount) = tokenIdx
END SUB

SUB __Parser_ValidateLabelReferences
    DIM refIdx AS LONG
    FOR refIdx = 1 TO __Parser_LabelRefCount
        DIM defIdx AS LONG
        FOR defIdx = 1 TO __Parser_LabelCount
            IF __Parser_LabelRefScopes(refIdx) = __Parser_LabelScopes(defIdx) _ANDALSO __Parser_LabelRefNames(refIdx) = __Parser_LabelNames(defIdx) THEN
                EXIT FOR
            END IF
        NEXT

        IF defIdx > __Parser_LabelCount THEN
            __Parser_ReportError "Label '" + __Parser_LabelRefNames(refIdx) + "' not defined", __Parser_LabelRefTokens(refIdx)
        END IF
    NEXT
END SUB

FUNCTION Parser_NewNode& (nodeType AS LONG, symValue AS STRING, fileName AS STRING, lineNumber AS LONG)
    Parser_NodeCount = Parser_NodeCount + 1
    IF Parser_NodeCount > UBOUND(Parser_Nodes) THEN
        REDIM _PRESERVE Parser_Nodes(0 TO UBOUND(Parser_Nodes) + 1000) AS Parser_Node
    END IF
    Parser_Nodes(Parser_NodeCount).nodeType = nodeType
    Parser_Nodes(Parser_NodeCount).rawValue = symValue
    ' Strip suffix for identifiers and procedures
    IF nodeType = PARSER_NODE_TYPE_IDENTIFIER _ORELSE nodeType = PARSER_NODE_TYPE_FUNCTION _ORELSE nodeType = PARSER_NODE_TYPE_SUB _ORELSE nodeType = PARSER_NODE_TYPE_CALL _ORELSE nodeType = PARSER_NODE_TYPE_PARAM _ORELSE nodeType = PARSER_NODE_TYPE_DIM _ORELSE nodeType = PARSER_NODE_TYPE_REDIM _ORELSE nodeType = PARSER_NODE_TYPE_REDIM_PRESERVE _ORELSE nodeType = PARSER_NODE_TYPE_ASSIGN _ORELSE nodeType = PARSER_NODE_TYPE_CONST _ORELSE nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS _ORELSE nodeType = PARSER_NODE_TYPE_MEMBER_ACCESS _ORELSE nodeType = PARSER_NODE_TYPE_TYPE_DEF THEN
        Parser_Nodes(Parser_NodeCount).value = __Symbols_EncodeDots(__Symbols_StripSuffix(symValue))
    ELSE
        Parser_Nodes(Parser_NodeCount).value = symValue
    END IF
    Parser_Nodes(Parser_NodeCount).firstChild = 0
    Parser_Nodes(Parser_NodeCount).nextSibling = 0
    Parser_Nodes(Parser_NodeCount).fileName = fileName
    Parser_Nodes(Parser_NodeCount).lineNumber = lineNumber
    Parser_NewNode = Parser_NodeCount
END FUNCTION

SUB Parser_AddChild (parentIdx AS LONG, childIdx AS LONG)
    IF parentIdx = 0 _ORELSE childIdx = 0 THEN EXIT SUB

    IF Parser_Nodes(parentIdx).firstChild = 0 THEN
        Parser_Nodes(parentIdx).firstChild = childIdx
    ELSE
        DIM lastChild AS LONG: lastChild = Parser_Nodes(parentIdx).firstChild
        WHILE Parser_Nodes(lastChild).nextSibling <> 0
            lastChild = Parser_Nodes(lastChild).nextSibling
        WEND
        Parser_Nodes(lastChild).nextSibling = childIdx
    END IF
END SUB

DIM SHARED Parser_ASTRoot AS LONG

FUNCTION __Parser_Match%% (tokenType AS LONG)
    IF __Parser_CurrentToken <= Lexer_TokenCount THEN
        IF Lexer_Tokens(__Parser_CurrentToken).tokenType = tokenType THEN
            __Parser_Match = _TRUE
            EXIT FUNCTION
        END IF
    END IF
    __Parser_Match = _FALSE
END FUNCTION

FUNCTION __Parser_Consume%% (tokenType AS LONG)
    IF __Parser_Match(tokenType) THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        __Parser_Consume = _TRUE
    ELSE
        __Parser_Consume = _FALSE
    END IF
END FUNCTION

FUNCTION __Parser_FormatToken$ (tokenIdx AS LONG)
    DIM token AS Lexer_Token: token = Lexer_Tokens(tokenIdx)
    SELECT CASE token.tokenType
        CASE LEXER_TOKEN_TYPE_STRING_LITERAL
            __Parser_FormatToken = _CHR_QUOTE + token.value + _CHR_QUOTE
        CASE LEXER_TOKEN_TYPE_IDENTIFIER, LEXER_TOKEN_TYPE_KEYWORD
            __Parser_FormatToken = UCASE$(token.value)
        CASE ELSE
            __Parser_FormatToken = token.value
    END SELECT
END FUNCTION

FUNCTION __Parser_FormatLine$ (startToken AS LONG, endToken AS LONG)
    DIM result AS STRING
    DIM i AS LONG
    FOR i = startToken TO endToken - 1
        DIM part AS STRING: part = __Parser_FormatToken(i)
        IF LEN(part) > 0 THEN
            IF LEN(result) > 0 THEN result = result + " "
            result = result + part
        END IF
    NEXT
    __Parser_FormatLine = result
END FUNCTION

FUNCTION __Parser_IsSupportSourceFile%% (fileName AS STRING)
    DIM fileUpper AS STRING: fileUpper = UCASE$(fileName)
    __Parser_IsSupportSourceFile = (INSTR(fileUpper, "INC/INTERNAL/") > 0)
END FUNCTION

FUNCTION __Parser_IsValidIdentifierName%% (nameWithSuffix AS STRING, fileName AS STRING)
    DIM baseName AS STRING: baseName = __Symbols_StripSuffix(nameWithSuffix)
    DIM nameLength AS LONG: nameLength = LEN(baseName)
    IF nameLength = 0 OR nameLength > 40 THEN EXIT FUNCTION

    IF NOT __Parser_IsSupportSourceFile(fileName) THEN
        IF nameLength >= 2 THEN
            IF ASC(baseName, 1) = _ASC_UNDERSCORE _ANDALSO ASC(baseName, 2) <> _ASC_UNDERSCORE THEN EXIT FUNCTION
        END IF
    END IF

    DIM hasAlphabetLetter AS _BYTE: hasAlphabetLetter = _FALSE
    DIM i AS LONG
    FOR i = 1 TO nameLength
        DIM c AS LONG: c = ASC(baseName, i)
        IF (c >= 65 AND c <= 90) OR (c >= 97 AND c <= 122) THEN
            hasAlphabetLetter = _TRUE
        ELSEIF (c >= 48 AND c <= 57) THEN
            ' Digit is fine
        ELSEIF c = 95 THEN
            ' Underscore is fine
        ELSEIF c = 46 THEN
            ' Dot is fine
            IF i = 1 OR i = nameLength THEN EXIT FUNCTION
        ELSE
            EXIT FUNCTION
        END IF
    NEXT

    IF NOT hasAlphabetLetter THEN EXIT FUNCTION

    DIM lastC AS LONG: lastC = ASC(baseName, nameLength)
    IF lastC = 95 OR lastC = 46 THEN EXIT FUNCTION

    __Parser_IsValidIdentifierName = _TRUE
END FUNCTION

SUB __Parser_ValidateIdentifierName (nameWithSuffix AS STRING, fileName AS STRING, tokenIdx AS LONG, errorMessage AS STRING)
    IF __Parser_IsValidIdentifierName(nameWithSuffix, fileName) THEN EXIT SUB
    __Parser_ReportError errorMessage, tokenIdx
END SUB

FUNCTION __Parser_IsNameToken%% (tokenIdx AS LONG, allowKeyword AS _BYTE)
    IF tokenIdx <= Lexer_TokenCount THEN
        IF Lexer_Tokens(tokenIdx).tokenType = LEXER_TOKEN_TYPE_IDENTIFIER THEN
            __Parser_IsNameToken = _TRUE
            EXIT FUNCTION
        END IF

        IF allowKeyword _ANDALSO Lexer_Tokens(tokenIdx).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
            __Parser_IsNameToken = _TRUE
            EXIT FUNCTION
        END IF
    END IF
END FUNCTION

FUNCTION __Parser_NameResolvesToUDT%% (nameWithSuffix AS STRING)
    DIM resolvedName AS STRING: resolvedName = __Parser_ResolveIdentifierName(nameWithSuffix)
    DIM symIdx AS LONG: symIdx = Symbols_GetIdx(resolvedName)
    IF symIdx <> 0 THEN
        __Parser_NameResolvesToUDT = (Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT _ORELSE LEN(Symbols_Symbols(symIdx).udtName) > 0)
    END IF
END FUNCTION

FUNCTION __Parser_ReadDottedName$ (allowMemberAccess AS _BYTE, allowLeadingKeyword AS _BYTE)
    IF NOT __Parser_IsNameToken(__Parser_CurrentToken, allowLeadingKeyword) THEN EXIT FUNCTION

    DIM nameValue AS STRING: nameValue = Lexer_Tokens(__Parser_CurrentToken).value
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    WHILE __Parser_CurrentToken + 1 <= Lexer_TokenCount
        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ".") THEN EXIT WHILE
        IF allowMemberAccess _ANDALSO __Parser_NameResolvesToUDT(nameValue) THEN EXIT WHILE
        IF NOT __Parser_IsNameToken(__Parser_CurrentToken + 1, _TRUE) THEN EXIT WHILE

        nameValue = nameValue + "." + Lexer_Tokens(__Parser_CurrentToken + 1).value
        __Parser_CurrentToken = __Parser_CurrentToken + 2
    WEND

    __Parser_ReadDottedName = nameValue
END FUNCTION

FUNCTION __Parser_GetSourceLine$ (fileName AS STRING, lineNumber AS LONG)
    DIM i AS LONG
    FOR i = 1 TO Preprocessor_LineCount
        IF Preprocessor_Lines(i).lineNumber = lineNumber _ANDALSO Preprocessor_Lines(i).fileName = fileName THEN
            __Parser_GetSourceLine = Preprocessor_Lines(i).content
            EXIT FUNCTION
        END IF
    NEXT
    __Parser_GetSourceLine = ""
END FUNCTION

FUNCTION __Parser_GetParentDir$ (path AS STRING)
    DIM normalizedPath AS STRING: normalizedPath = path

    DO WHILE LEN(normalizedPath) > 0
        DIM tail AS STRING: tail = RIGHT$(normalizedPath, 1)
        IF tail = "/" _ORELSE tail = "\" THEN
            normalizedPath = LEFT$(normalizedPath, LEN(normalizedPath) - 1)
        ELSE
            EXIT DO
        END IF
    LOOP

    DIM i AS LONG
    FOR i = LEN(normalizedPath) TO 1 STEP -1
        DIM c AS STRING: c = MID$(normalizedPath, i, 1)
        IF c = "/" _ORELSE c = "\" THEN
            __Parser_GetParentDir = LEFT$(normalizedPath, i)
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

FUNCTION __Parser_GetProjectRoot$ ()
    DIM candidate AS STRING: candidate = _STARTDIR$
    DIM i AS LONG

    FOR i = 1 TO 10
        IF _FILEEXISTS(candidate + "lib/src/qbx64.hpp") _ANDALSO _DIREXISTS(candidate + "lib/rtl") _ANDALSO _DIREXISTS(candidate + "inc") THEN
            __Parser_GetProjectRoot = candidate
            EXIT FUNCTION
        END IF

        DIM parentDir AS STRING: parentDir = __Parser_GetParentDir(candidate)
        IF LEN(parentDir) = 0 _ORELSE parentDir = candidate THEN EXIT FOR
        candidate = parentDir
    NEXT

    __Parser_GetProjectRoot = _STARTDIR$
END FUNCTION

SUB __Parser_ReportErrorWithFormat (message AS STRING, tokenIdx AS LONG, includeFormattedCause AS _BYTE, useFormattedLineText AS _BYTE)
    DIM errorToken AS LONG: errorToken = tokenIdx
    IF errorToken < 1 THEN errorToken = 1
    IF errorToken > Lexer_TokenCount THEN errorToken = Lexer_TokenCount

    DIM startToken AS LONG: startToken = errorToken
    WHILE startToken > 1
        IF Lexer_Tokens(startToken - 1).tokenType = LEXER_TOKEN_TYPE_EOL THEN EXIT WHILE
        startToken = startToken - 1
    WEND

    DIM endToken AS LONG: endToken = errorToken
    WHILE endToken <= Lexer_TokenCount
        IF Lexer_Tokens(endToken).tokenType = LEXER_TOKEN_TYPE_EOL THEN EXIT WHILE
        endToken = endToken + 1
    WEND
    
    DIM formattedLine AS STRING: formattedLine = __Parser_FormatLine(startToken, endToken)
    DIM lineText AS STRING
    IF useFormattedLineText THEN
        lineText = formattedLine
    ELSE
        lineText = __Parser_GetSourceLine(Lexer_Tokens(errorToken).fileName, Lexer_Tokens(errorToken).lineNumber)
        IF LEN(lineText) = 0 THEN lineText = formattedLine
        lineText = _TRIM$(lineText)
    END IF
    
    _ECHO ""
    _ECHO message
    _ECHO "Caused by (or after):" + _IIF(includeFormattedCause, formattedLine, "")
    _ECHO "LINE " + _TRIM$(STR$(Lexer_Tokens(errorToken).lineNumber)) + ":" + lineText
    Compiler_RequestAbort message
    __Parser_CurrentToken = Lexer_TokenCount + 1
    EXIT SUB
END SUB

SUB __Parser_ReportError (message AS STRING, tokenIdx AS LONG)
    __Parser_ReportErrorWithFormat message, tokenIdx, _TRUE, _FALSE
END SUB

FUNCTION __Parser_ParseSizedTypeValue&& (allowConstants AS _BYTE)
    IF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) THEN
        __Parser_ParseSizedTypeValue = VAL(Lexer_Tokens(__Parser_CurrentToken).value)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        EXIT FUNCTION
    END IF

    IF allowConstants _ANDALSO __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
        DIM constIdx AS LONG: constIdx = Symbols_GetScopedConstIdx(__Parser_CurrentProcedure, Lexer_Tokens(__Parser_CurrentToken).value)
        IF constIdx <> 0 _ANDALSO Symbols_Symbols(constIdx).isConstant THEN
            SELECT CASE Symbols_Symbols(constIdx).dataType
                CASE SYMBOLS_TYPE_STRING
                    __Parser_ParseSizedTypeValue = -1
                    EXIT FUNCTION
                CASE SYMBOLS_TYPE_SINGLE, SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
                    DIM constFloatValue AS _FLOAT: constFloatValue = Symbols_Symbols(constIdx).constFloatValue
                    DIM constIntValue AS _INTEGER64: constIntValue = FIX(constFloatValue)
                    IF constFloatValue <> constIntValue THEN
                        __Parser_ParseSizedTypeValue = -1
                        EXIT FUNCTION
                    END IF
                    __Parser_ParseSizedTypeValue = constIntValue
                CASE ELSE
                    IF Symbols_IsUnsignedType(Symbols_Symbols(constIdx).dataType) THEN
                        __Parser_ParseSizedTypeValue = Symbols_Symbols(constIdx).constUIntValue
                    ELSE
                        __Parser_ParseSizedTypeValue = Symbols_Symbols(constIdx).constIntValue
                    END IF
            END SELECT
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            EXIT FUNCTION
        END IF
    END IF

    __Parser_ParseSizedTypeValue = -1
END FUNCTION

FUNCTION __Parser_ParseType%%
    __Parser_LastUDTName = ""
    __Parser_LastFixedStringLength = 0
    __Parser_LastBitLength = 0
    __Parser_LastTypeStartToken = __Parser_CurrentToken
    __Parser_LastTypeHadAs = _FALSE
    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "AS" THEN
            __Parser_LastTypeHadAs = _TRUE
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            __Parser_LastTypeStartToken = __Parser_CurrentToken
            DIM isUnsigned AS _BYTE: isUnsigned = _FALSE

            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "_UNSIGNED" THEN
                isUnsigned = _TRUE
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            END IF

            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                DIM kt AS STRING: kt = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
                __Parser_CurrentToken = __Parser_CurrentToken + 1

                SELECT CASE kt
                    CASE "LONG"
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_LONG)
                        EXIT FUNCTION
                    CASE "STRING"
                        IF NOT isUnsigned THEN
                            IF (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "*" THEN
                                __Parser_CurrentToken = __Parser_CurrentToken + 1
                                DIM fixedStringLength AS _INTEGER64: fixedStringLength = __Parser_ParseSizedTypeValue(_TRUE)
                                IF fixedStringLength < 1 _ORELSE fixedStringLength > 2147483647 THEN
                                    __Parser_ReportError "Expected STRING * number/constant", __Parser_LastTypeStartToken
                                END IF
                                __Parser_LastFixedStringLength = CLNG(fixedStringLength)
                            END IF
                            __Parser_ParseType = SYMBOLS_TYPE_STRING
                            EXIT FUNCTION
                        END IF
                    CASE "_BIT"
                        DIM bitLength AS _INTEGER64: bitLength = 1
                        IF (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "*" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                            bitLength = __Parser_ParseSizedTypeValue(_TRUE)
                            IF bitLength < 1 THEN
                                __Parser_ReportError "Expected _BIT * number", __Parser_LastTypeStartToken
                            END IF
                        END IF
                        IF bitLength > 64 THEN
                            __Parser_ReportError "Invalid size after _BIT *", __Parser_LastTypeStartToken
                        END IF
                        __Parser_LastBitLength = CLNG(bitLength)
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_UBIT, SYMBOLS_TYPE_BIT)
                        EXIT FUNCTION
                    CASE "_BYTE"
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_BYTE)
                        EXIT FUNCTION
                    CASE "INTEGER"
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_INTEGER)
                        EXIT FUNCTION
                    CASE "_INTEGER64"
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_INTEGER64)
                        EXIT FUNCTION
                    CASE "SINGLE"
                        IF NOT isUnsigned THEN
                            __Parser_ParseType = SYMBOLS_TYPE_SINGLE
                            EXIT FUNCTION
                        END IF
                    CASE "DOUBLE"
                        IF NOT isUnsigned THEN
                            __Parser_ParseType = SYMBOLS_TYPE_DOUBLE
                            EXIT FUNCTION
                        END IF
                    CASE "_FLOAT"
                        IF NOT isUnsigned THEN
                            __Parser_ParseType = SYMBOLS_TYPE_FLOAT
                            EXIT FUNCTION
                        END IF
                    CASE "_OFFSET"
                        __Parser_ParseType = _IIF(isUnsigned, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_OFFSET)
                        EXIT FUNCTION
                    CASE "_MEM"
                        IF NOT isUnsigned THEN
                            __Parser_LastUDTName = "__MEM"
                            __Parser_ParseType = SYMBOLS_TYPE_MEM
                            EXIT FUNCTION
                        END IF
                END SELECT
            ELSEIF NOT isUnsigned _ANDALSO __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                __Parser_LastUDTName = Lexer_Tokens(__Parser_CurrentToken).value
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                __Parser_ParseType = SYMBOLS_TYPE_UDT
                EXIT FUNCTION
            END IF
        END IF
    END IF
    __Parser_ParseType = SYMBOLS_TYPE_UNKNOWN
END FUNCTION

FUNCTION __Parser_ParseTypeLiteralArgument& (fileName AS STRING, lineNumber AS LONG)
    DIM startToken AS LONG: startToken = __Parser_CurrentToken
    DIM isUnsigned AS _BYTE: isUnsigned = _FALSE
    DIM dataType AS LONG: dataType = SYMBOLS_TYPE_UNKNOWN

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "_UNSIGNED" THEN
        isUnsigned = _TRUE
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        DIM keywordText AS STRING: keywordText = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        SELECT CASE keywordText
            CASE "_BYTE"
                dataType = _IIF(isUnsigned, SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_BYTE)
            CASE "INTEGER"
                dataType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_INTEGER)
            CASE "LONG"
                dataType = _IIF(isUnsigned, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_LONG)
            CASE "_INTEGER64"
                dataType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_INTEGER64)
            CASE "_OFFSET"
                dataType = _IIF(isUnsigned, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_OFFSET)
            CASE "SINGLE"
                IF NOT isUnsigned THEN dataType = SYMBOLS_TYPE_SINGLE
            CASE "DOUBLE"
                IF NOT isUnsigned THEN dataType = SYMBOLS_TYPE_DOUBLE
            CASE "_FLOAT"
                IF NOT isUnsigned THEN dataType = SYMBOLS_TYPE_FLOAT
        END SELECT
    END IF

    IF dataType = SYMBOLS_TYPE_UNKNOWN THEN
        __Parser_CurrentToken = startToken
        __Parser_ParseTypeLiteralArgument = 0
    ELSE
        __Parser_ParseTypeLiteralArgument = Parser_NewNode(PARSER_NODE_TYPE_TYPE_LITERAL, _TRIM$(STR$(dataType)), fileName, lineNumber)
    END IF
END FUNCTION

SUB __Parser_ParseRangesInto (parentNode AS LONG, fileName AS STRING, lineNumber AS LONG, hadParens AS _BYTE)
    IF parentNode = 0 THEN EXIT SUB

    hadParens = _FALSE
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
        hadParens = _TRUE
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        WHILE __Parser_CurrentToken <= Lexer_TokenCount
            IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                EXIT WHILE
            END IF

            DIM startToken AS LONG: startToken = __Parser_CurrentToken
            DIM expr1 AS LONG: expr1 = __Parser_ParseExpression
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "TO" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                DIM expr2 AS LONG: expr2 = __Parser_ParseExpression
                DIM rangeNode AS LONG: rangeNode = Parser_NewNode(PARSER_NODE_TYPE_RANGE, "", fileName, lineNumber)
                Parser_AddChild rangeNode, expr1
                Parser_AddChild rangeNode, expr2
                Parser_AddChild parentNode, rangeNode
            ELSE
                DIM rangeNode2 AS LONG: rangeNode2 = Parser_NewNode(PARSER_NODE_TYPE_RANGE, "", fileName, lineNumber)
                DIM lowerNode AS LONG: lowerNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, LTRIM$(STR$(__Parser_ArrayBase)), fileName, lineNumber)
                Parser_AddChild rangeNode2, lowerNode
                Parser_AddChild rangeNode2, expr1
                Parser_AddChild parentNode, rangeNode2
            END IF

            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            ELSEIF __Parser_CurrentToken = startToken THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            END IF
        WEND
    END IF
END SUB

SUB __Parser_RegisterArrayMetadata (symIdx AS LONG, firstRangeNode AS LONG, isDynamicArray AS _BYTE, fixedStringLength AS LONG, bitLength AS LONG)
    IF symIdx = 0 THEN EXIT SUB

    Symbols_Symbols(symIdx).fixedStringLength = fixedStringLength
    Symbols_Symbols(symIdx).bitLength = bitLength
    Symbols_Symbols(symIdx).isDynamicArray = isDynamicArray
    Symbols_Symbols(symIdx).arrayRangeNode = firstRangeNode

    IF firstRangeNode <> 0 THEN
        Symbols_Symbols(symIdx).isArray = _TRUE
        Symbols_Symbols(symIdx).arrayLowerBoundNode = Parser_Nodes(firstRangeNode).firstChild
        IF Symbols_Symbols(symIdx).arrayLowerBoundNode <> 0 THEN
            Symbols_Symbols(symIdx).arrayUpperBoundNode = Parser_Nodes(Symbols_Symbols(symIdx).arrayLowerBoundNode).nextSibling
        ELSE
            Symbols_Symbols(symIdx).arrayUpperBoundNode = 0
        END IF

        DIM rangeCount AS LONG
        DIM walkRangeNode AS LONG: walkRangeNode = firstRangeNode
        WHILE walkRangeNode <> 0
            rangeCount = rangeCount + 1
            walkRangeNode = Parser_Nodes(walkRangeNode).nextSibling
        WEND
        Symbols_Symbols(symIdx).arrayDimensions = rangeCount
    ELSEIF isDynamicArray THEN
        Symbols_Symbols(symIdx).isArray = _TRUE
        Symbols_Symbols(symIdx).arrayDimensions = 1
        Symbols_Symbols(symIdx).arrayLowerBoundNode = 0
        Symbols_Symbols(symIdx).arrayUpperBoundNode = 0
    ELSE
        Symbols_Symbols(symIdx).isArray = _FALSE
        Symbols_Symbols(symIdx).arrayDimensions = 0
        Symbols_Symbols(symIdx).arrayLowerBoundNode = 0
        Symbols_Symbols(symIdx).arrayUpperBoundNode = 0
    END IF
END SUB

FUNCTION __Parser_ParseDimStatement& (fileName AS STRING, lineNumber AS LONG, isRedim AS _BYTE, isStatic AS _BYTE)
    DIM dummyRes AS _BYTE
    DIM isShared AS _BYTE: isShared = isStatic
    DIM isPreserve AS _BYTE: isPreserve = _FALSE
    DIM defaultDt AS _BYTE: defaultDt = SYMBOLS_TYPE_UNKNOWN
    DIM defaultUdtName AS STRING
    DIM defaultFixedStringLength AS LONG
    DIM defaultBitLength AS LONG
    DIM defaultTypeHadAs AS _BYTE: defaultTypeHadAs = _FALSE
    DIM resultNode AS LONG
    DIM listBlockNode AS LONG
    DIM allowInitializer AS _BYTE: allowInitializer = (NOT isStatic)

    __Parser_LastUDTName = ""
    __Parser_LastFixedStringLength = 0
    __Parser_LastBitLength = 0
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF isRedim THEN
        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
            IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "_PRESERVE" THEN
                isPreserve = _TRUE
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            END IF
        END IF
    END IF

    IF NOT isRedim THEN
        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
            IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "SHARED" THEN
                isShared = _TRUE
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            END IF
        END IF

        defaultDt = __Parser_ParseType
        defaultUdtName = __Parser_LastUDTName
        defaultFixedStringLength = __Parser_LastFixedStringLength
        defaultBitLength = __Parser_LastBitLength
        defaultTypeHadAs = __Parser_LastTypeHadAs
        IF LEN(__Parser_LastUDTName) = 0 _ANDALSO defaultDt = SYMBOLS_TYPE_UNKNOWN THEN
            ' Might be just DIM var
        END IF
    END IF

    WHILE __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER)
        DIM dt AS _BYTE: dt = defaultDt
        DIM udtNameD AS STRING: udtNameD = defaultUdtName
        DIM fixedStringLength AS LONG: fixedStringLength = defaultFixedStringLength
        DIM bitLength AS LONG: bitLength = defaultBitLength
        DIM itemTypeHadAs AS _BYTE: itemTypeHadAs = defaultTypeHadAs

        __Parser_LastUDTName = udtNameD
        __Parser_LastFixedStringLength = fixedStringLength
        __Parser_LastBitLength = bitLength
        __Parser_LastTypeHadAs = itemTypeHadAs

        DIM varNameToken AS LONG: varNameToken = __Parser_CurrentToken
        DIM varName AS STRING: varName = __Parser_ReadDottedName(_TRUE, _FALSE)
        __Parser_ValidateIdentifierName varName, Lexer_Tokens(varNameToken).fileName, varNameToken, "Invalid variable name"

        DIM dimNodeType AS LONG: dimNodeType = PARSER_NODE_TYPE_DIM
        IF isRedim THEN
            IF isPreserve THEN
                dimNodeType = PARSER_NODE_TYPE_REDIM_PRESERVE
            ELSE
                dimNodeType = PARSER_NODE_TYPE_REDIM
            END IF
        END IF
        DIM dimNode AS LONG: dimNode = Parser_NewNode(dimNodeType, varName, fileName, lineNumber)
        DIM hadParens AS _BYTE
        __Parser_ParseRangesInto dimNode, fileName, lineNumber, hadParens
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." THEN
            DIM dimError AS STRING
            IF isRedim THEN
                dimError = _IIF(isPreserve, "REDIM: Expected ,", "REDIM: Expected ,")
            ELSEIF isStatic THEN
                dimError = "STATIC: Expected ,"
            ELSE
                dimError = "DIM: Expected ,"
            END IF
            __Parser_ReportError dimError, __Parser_CurrentToken
        END IF

        IF dt = SYMBOLS_TYPE_UNKNOWN THEN
            dt = __Parser_ParseType
            udtNameD = __Parser_LastUDTName
            fixedStringLength = __Parser_LastFixedStringLength
            bitLength = __Parser_LastBitLength
            itemTypeHadAs = __Parser_LastTypeHadAs
        END IF

        DIM initExpr AS LONG: initExpr = 0
        IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "=" THEN
            IF NOT allowInitializer THEN
                IF isRedim THEN
                    __Parser_ReportError "REDIM initializers are not supported", __Parser_CurrentToken
                ELSE
                    __Parser_ReportError "STATIC initializers are not supported", __Parser_CurrentToken
                END IF
            END IF

            __Parser_CurrentToken = __Parser_CurrentToken + 1
            initExpr = __Parser_ParseExpression
            IF initExpr = 0 THEN
                __Parser_ReportError "Expected initializer expression", __Parser_CurrentToken
            END IF
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "AS" THEN
                __Parser_ReportError "Expected AS type before =", __Parser_CurrentToken
            END IF
        END IF

        IF dt = SYMBOLS_TYPE_UNKNOWN THEN
            dt = __Parser_GetNameTypeFromSuffix(varName)
        END IF

        DIM hasExplicitSuffix AS _BYTE: hasExplicitSuffix = (LEN(Symbols_GetSuffix(varName)) > 0)
        DIM bindPlainName AS _BYTE: bindPlainName = (itemTypeHadAs _ANDALSO NOT hasExplicitSuffix)
        DIM storedName AS STRING
        IF bindPlainName THEN
            IF __Parser_UseScopedLocalStorage(isShared) THEN
                storedName = Symbols_MakeScopedLocalName(__Parser_CurrentProcedure, varName)
            ELSE
                storedName = __Symbols_EncodeDots(__Symbols_StripSuffix(varName))
            END IF
        ELSE
            storedName = __Parser_GetTypedStoredName(varName, dt, __Parser_UseScopedLocalStorage(isShared))
        END IF
        Parser_Nodes(dimNode).value = storedName

        IF LEN(udtNameD) = 0 THEN udtNameD = Symbols_GetBuiltinUDTName(dt)

        IF dt = SYMBOLS_TYPE_UDT _ANDALSO LEN(udtNameD) > 0 _ANDALSO Symbols_GetUDTIdx(udtNameD) = 0 THEN
            IF LEFT$(UCASE$(udtNameD), 6) = "STRING" THEN
                __Parser_ReportError "Expected STRING * number/constant", __Parser_LastTypeStartToken
            ELSE
                __Parser_ReportError "Unknown type", __Parser_LastTypeStartToken
            END IF
        END IF

        DIM symIdx AS LONG: symIdx = Symbols_GetIdx(storedName)
        DIM createdSymbol AS _BYTE: createdSymbol = _FALSE
        IF symIdx = 0 THEN
            symIdx = Symbols_Add(storedName, dt, _FALSE, isShared)
            createdSymbol = _TRUE
        END IF

        Symbols_Symbols(symIdx).bindPlainName = bindPlainName
        IF dt <> SYMBOLS_TYPE_UNKNOWN THEN
            Symbols_Symbols(symIdx).dataType = dt
        ELSE
            dt = Symbols_Symbols(symIdx).dataType
        END IF

        IF LEN(udtNameD) = 0 THEN
            udtNameD = Symbols_Symbols(symIdx).udtName
        END IF
        Symbols_Symbols(symIdx).udtName = udtNameD
        Symbols_Symbols(symIdx).isShared = Symbols_Symbols(symIdx).isShared _ORELSE isShared

        IF dt = SYMBOLS_TYPE_STRING _ANDALSO fixedStringLength = 0 THEN
            fixedStringLength = Symbols_Symbols(symIdx).fixedStringLength
        END IF

        IF Symbols_IsBitType(dt) THEN
            IF bitLength = 0 THEN bitLength = Symbols_Symbols(symIdx).bitLength
            IF bitLength = 0 THEN bitLength = 1
            IF Parser_Nodes(dimNode).firstChild <> 0 _ANDALSO bitLength > 63 THEN
                __Parser_ReportError "Cannot create a _BIT array of size > 63 bits", __Parser_LastTypeStartToken
            END IF
        ELSE
            bitLength = 0
        END IF

        DIM isDynamicArrayDecl AS _BYTE: isDynamicArrayDecl = (isRedim _ORELSE (hadParens _ANDALSO Parser_Nodes(dimNode).firstChild = 0))
        __Parser_RegisterArrayMetadata symIdx, Parser_Nodes(dimNode).firstChild, isDynamicArrayDecl, fixedStringLength, bitLength

        DIM itemResultNode AS LONG
        IF isRedim _ANDALSO createdSymbol THEN
            DIM blockNode AS LONG: blockNode = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "REDIM", fileName, lineNumber)
            DIM declNode AS LONG: declNode = Parser_NewNode(PARSER_NODE_TYPE_DIM, storedName, fileName, lineNumber)
            Parser_AddChild blockNode, declNode
            Parser_AddChild blockNode, dimNode
            itemResultNode = blockNode
        ELSE
            itemResultNode = dimNode
        END IF

        IF initExpr <> 0 THEN
            IF isRedim THEN
                __Parser_ReportError "REDIM does not support initializers", varNameToken
            END IF
            IF Parser_Nodes(dimNode).firstChild <> 0 THEN
                __Parser_ReportError "DIM initializer only supports scalar variables", varNameToken
            END IF
            IF dt = SYMBOLS_TYPE_UDT _ORELSE dt = SYMBOLS_TYPE_MEM THEN
                __Parser_ReportError "DIM initializer only supports primitive types", varNameToken
            END IF

            DIM initBlockNode AS LONG: initBlockNode = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "DIMINIT", fileName, lineNumber)
            DIM targetNode AS LONG: targetNode = Parser_NewNode(PARSER_NODE_TYPE_IDENTIFIER, storedName, fileName, lineNumber)
            DIM assignNode AS LONG: assignNode = Parser_NewNode(PARSER_NODE_TYPE_ASSIGN, _TRIM$(STR$(targetNode)), fileName, lineNumber)
            Parser_AddChild assignNode, initExpr
            Parser_AddChild initBlockNode, itemResultNode
            Parser_AddChild initBlockNode, assignNode
            itemResultNode = initBlockNode
        END IF

        IF resultNode = 0 THEN
            resultNode = itemResultNode
        ELSE
            IF listBlockNode = 0 THEN
                listBlockNode = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, _IIF(isRedim, "REDIM", _IIF(isStatic, "STATIC", "DIM")), fileName, lineNumber)
                Parser_AddChild listBlockNode, resultNode
                resultNode = listBlockNode
            END IF
            Parser_AddChild listBlockNode, itemResultNode
        END IF

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            EXIT WHILE
        END IF
    WEND

    IF resultNode <> 0 THEN
        dummyRes = __Parser_ConsumeStatementTerminator
        __Parser_ParseDimStatement = resultNode
        EXIT FUNCTION
    END IF

    __Parser_ParseDimStatement = 0
END FUNCTION

FUNCTION __Parser_GetPromotedNumericType%% (leftType AS LONG, rightType AS LONG)
    __Parser_GetPromotedNumericType = Symbols_GetPromotedArithmeticType(leftType, rightType)
END FUNCTION

SUB __Parser_AddKnownProcedureName (procName AS STRING)
    IF LEN(procName) = 0 THEN EXIT SUB

    DIM procedureName AS STRING: procedureName = UCASE$(__Symbols_StripSuffix(procName))
    DIM i AS LONG
    FOR i = 1 TO __Parser_KnownProcedureCount
        IF __Parser_KnownProcedureNames(i) = procedureName THEN EXIT SUB
    NEXT

    __Parser_KnownProcedureCount = __Parser_KnownProcedureCount + 1
    IF __Parser_KnownProcedureCount > UBOUND(__Parser_KnownProcedureNames) THEN
        REDIM _PRESERVE __Parser_KnownProcedureNames(0 TO UBOUND(__Parser_KnownProcedureNames) + 32) AS STRING
    END IF
    __Parser_KnownProcedureNames(__Parser_KnownProcedureCount) = procedureName
END SUB

FUNCTION __Parser_IsKnownProcedureName%% (procName AS STRING)
    DIM procedureName AS STRING: procedureName = UCASE$(__Symbols_StripSuffix(procName))
    DIM i AS LONG
    FOR i = 1 TO __Parser_KnownProcedureCount
        IF __Parser_KnownProcedureNames(i) = procedureName THEN
            __Parser_IsKnownProcedureName = _TRUE
            EXIT FUNCTION
        END IF
    NEXT
    __Parser_IsKnownProcedureName = _FALSE
END FUNCTION

SUB __Parser_ScanGlobalOptionsAndProcedures
    DIM tokenIdx AS LONG
    FOR tokenIdx = 1 TO Lexer_TokenCount
        IF Lexer_Tokens(tokenIdx).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
            DIM keywordText AS STRING: keywordText = UCASE$(Lexer_Tokens(tokenIdx).value)
            IF keywordText = "OPTION" THEN
                IF tokenIdx + 1 <= Lexer_TokenCount _ANDALSO Lexer_Tokens(tokenIdx + 1).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                    DIM optionKeyword AS STRING: optionKeyword = UCASE$(Lexer_Tokens(tokenIdx + 1).value)
                    IF optionKeyword = "_EXPLICIT" THEN
                        __Parser_OptionExplicit = _TRUE
                        __Parser_OptionExplicitArray = _TRUE
                    ELSEIF optionKeyword = "_EXPLICITARRAY" THEN
                        __Parser_OptionExplicitArray = _TRUE
                    END IF
                END IF
            ELSEIF keywordText = "FUNCTION" _ORELSE keywordText = "SUB" THEN
                IF tokenIdx + 1 <= Lexer_TokenCount _ANDALSO Lexer_Tokens(tokenIdx + 1).tokenType = LEXER_TOKEN_TYPE_IDENTIFIER THEN
                    DIM procNameIdx AS LONG: procNameIdx = tokenIdx + 1
                    DIM procName AS STRING: procName = Lexer_Tokens(procNameIdx).value
                    WHILE procNameIdx + 2 <= Lexer_TokenCount
                        IF Lexer_Tokens(procNameIdx + 1).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(procNameIdx + 1).value = "." _ANDALSO __Parser_IsNameToken(procNameIdx + 2, _TRUE) THEN
                            procName = procName + "." + Lexer_Tokens(procNameIdx + 2).value
                            procNameIdx = procNameIdx + 2
                        ELSE
                            EXIT WHILE
                        END IF
                    WEND
                    __Parser_AddKnownProcedureName procName
                END IF
            ELSEIF keywordText = "DECLARE" THEN
                IF tokenIdx + 2 <= Lexer_TokenCount THEN
                    IF Lexer_Tokens(tokenIdx + 1).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                        DIM declareKeyword AS STRING: declareKeyword = UCASE$(Lexer_Tokens(tokenIdx + 1).value)
                        IF (declareKeyword = "FUNCTION" _ORELSE declareKeyword = "SUB") _ANDALSO Lexer_Tokens(tokenIdx + 2).tokenType = LEXER_TOKEN_TYPE_IDENTIFIER THEN
                            DIM declareNameIdx AS LONG: declareNameIdx = tokenIdx + 2
                            DIM declareName AS STRING: declareName = Lexer_Tokens(declareNameIdx).value
                            WHILE declareNameIdx + 2 <= Lexer_TokenCount
                                IF Lexer_Tokens(declareNameIdx + 1).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(declareNameIdx + 1).value = "." _ANDALSO __Parser_IsNameToken(declareNameIdx + 2, _TRUE) THEN
                                    declareName = declareName + "." + Lexer_Tokens(declareNameIdx + 2).value
                                    declareNameIdx = declareNameIdx + 2
                                ELSE
                                    EXIT WHILE
                                END IF
                            WEND
                            __Parser_AddKnownProcedureName declareName
                        END IF
                    END IF
                END IF
            END IF
        END IF
    NEXT
END SUB

FUNCTION __Parser_GetNameTypeFromSuffix%% (nameWithSuffix AS STRING)
    DIM explicitType AS LONG: explicitType = Symbols_GetTypeFromSuffix(nameWithSuffix, SYMBOLS_TYPE_UNKNOWN)
    IF explicitType <> SYMBOLS_TYPE_UNKNOWN THEN
        __Parser_GetNameTypeFromSuffix = explicitType
        EXIT FUNCTION
    END IF

    DIM baseName AS STRING: baseName = __Symbols_StripSuffix(nameWithSuffix)
    IF LEN(baseName) > 0 THEN
        DIM letterCode AS LONG: letterCode = ASC(UCASE$(LEFT$(baseName, 1)))
        IF letterCode >= __ASCII_UPPER_A _ANDALSO letterCode <= __ASCII_UPPER_Z THEN
            __Parser_GetNameTypeFromSuffix = __Parser_DefaultTypeByLetter(letterCode)
            EXIT FUNCTION
        END IF
    END IF

    __Parser_GetNameTypeFromSuffix = SYMBOLS_TYPE_SINGLE
END FUNCTION

FUNCTION __Parser_UseScopedLocalStorage%% (isShared AS _BYTE)
    __Parser_UseScopedLocalStorage = (LEN(__Parser_CurrentProcedure) > 0 _ANDALSO NOT isShared)
END FUNCTION

FUNCTION __Parser_GetTypedStoredName$ (nameWithSuffix AS STRING, dataType AS LONG, useScopedLocal AS _BYTE)
    DIM storedName AS STRING: storedName = Symbols_MakeTypedName(__Symbols_StripSuffix(nameWithSuffix), dataType)
    IF useScopedLocal _ANDALSO LEN(__Parser_CurrentProcedure) > 0 THEN
        __Parser_GetTypedStoredName = Symbols_MakeScopedLocalName(__Parser_CurrentProcedure, storedName)
    ELSE
        __Parser_GetTypedStoredName = storedName
    END IF
END FUNCTION

FUNCTION __Parser_IsOuterSymbolVisible%% (symIdx AS LONG)
    IF symIdx = 0 THEN EXIT FUNCTION

    IF LEN(__Parser_CurrentProcedure) = 0 THEN
        __Parser_IsOuterSymbolVisible = _TRUE
    ELSE
        __Parser_IsOuterSymbolVisible = (Symbols_Symbols(symIdx).isShared _ORELSE Symbols_Symbols(symIdx).isConstant)
    END IF
END FUNCTION

FUNCTION __Parser_GetPlainBindingIdx& (nameWithSuffix AS STRING)
    DIM explicitType AS LONG: explicitType = Symbols_GetTypeFromSuffix(nameWithSuffix, SYMBOLS_TYPE_UNKNOWN)

    IF LEN(__Parser_CurrentProcedure) > 0 THEN
        DIM localName AS STRING: localName = Symbols_MakeScopedLocalName(__Parser_CurrentProcedure, nameWithSuffix)
        DIM localIdx AS LONG: localIdx = Symbols_GetIdx(localName)
        IF localIdx <> 0 _ANDALSO Symbols_Symbols(localIdx).bindPlainName THEN
            IF explicitType = SYMBOLS_TYPE_UNKNOWN _ORELSE Symbols_Symbols(localIdx).dataType = explicitType THEN
                __Parser_GetPlainBindingIdx = localIdx
                EXIT FUNCTION
            END IF
        END IF
    END IF

    DIM globalIdx AS LONG: globalIdx = Symbols_GetIdx(__Symbols_StripSuffix(nameWithSuffix))
    IF globalIdx <> 0 _ANDALSO Symbols_Symbols(globalIdx).bindPlainName _ANDALSO __Parser_IsOuterSymbolVisible(globalIdx) THEN
        IF explicitType = SYMBOLS_TYPE_UNKNOWN _ORELSE Symbols_Symbols(globalIdx).dataType = explicitType THEN
            __Parser_GetPlainBindingIdx = globalIdx
            EXIT FUNCTION
        END IF
    END IF

    __Parser_GetPlainBindingIdx = 0
END FUNCTION

FUNCTION __Parser_IsConstReferenceTypeCompatible%% (symbolType AS LONG, requestedType AS LONG)
    IF requestedType = SYMBOLS_TYPE_UNKNOWN _ORELSE symbolType = requestedType THEN
        __Parser_IsConstReferenceTypeCompatible = _TRUE
        EXIT FUNCTION
    END IF

    IF (symbolType = SYMBOLS_TYPE_INTEGER64 _ANDALSO requestedType = SYMBOLS_TYPE_OFFSET) _ORELSE (symbolType = SYMBOLS_TYPE_OFFSET _ANDALSO requestedType = SYMBOLS_TYPE_INTEGER64) THEN
        __Parser_IsConstReferenceTypeCompatible = _TRUE
        EXIT FUNCTION
    END IF

    IF (symbolType = SYMBOLS_TYPE_UINTEGER64 _ANDALSO requestedType = SYMBOLS_TYPE_UOFFSET) _ORELSE (symbolType = SYMBOLS_TYPE_UOFFSET _ANDALSO requestedType = SYMBOLS_TYPE_UINTEGER64) THEN
        __Parser_IsConstReferenceTypeCompatible = _TRUE
        EXIT FUNCTION
    END IF

    __Parser_IsConstReferenceTypeCompatible = _FALSE
END FUNCTION

FUNCTION __Parser_GetMatchingConstIdx& (nameWithSuffix AS STRING)
    DIM explicitType AS LONG: explicitType = Symbols_GetTypeFromSuffix(nameWithSuffix, SYMBOLS_TYPE_UNKNOWN)

    IF LEN(__Parser_CurrentProcedure) > 0 THEN
        DIM localConstName AS STRING: localConstName = Symbols_MakeScopedConstName(__Parser_CurrentProcedure, nameWithSuffix)
        DIM localConstIdx AS LONG: localConstIdx = Symbols_GetIdx(localConstName)
        IF localConstIdx <> 0 _ANDALSO Symbols_Symbols(localConstIdx).isConstant THEN
            IF __Parser_IsConstReferenceTypeCompatible(Symbols_Symbols(localConstIdx).dataType, explicitType) THEN
                __Parser_GetMatchingConstIdx = localConstIdx
                EXIT FUNCTION
            END IF
        END IF
    END IF

    DIM globalConstIdx AS LONG: globalConstIdx = Symbols_GetIdx(__Symbols_StripSuffix(nameWithSuffix))
    IF globalConstIdx <> 0 _ANDALSO Symbols_Symbols(globalConstIdx).isConstant THEN
        IF __Parser_IsConstReferenceTypeCompatible(Symbols_Symbols(globalConstIdx).dataType, explicitType) THEN
            __Parser_GetMatchingConstIdx = globalConstIdx
            EXIT FUNCTION
        END IF
    END IF

    __Parser_GetMatchingConstIdx = 0
END FUNCTION

SUB __Parser_ClearPendingImplicitDecls
    __Parser_PendingImplicitDeclCount = 0
END SUB

SUB __Parser_AddPendingImplicitDecl (declNode AS LONG)
    IF declNode = 0 THEN EXIT SUB

    DIM i AS LONG
    FOR i = 1 TO __Parser_PendingImplicitDeclCount
        IF Parser_Nodes(__Parser_PendingImplicitDecls(i)).value = Parser_Nodes(declNode).value THEN EXIT SUB
    NEXT

    __Parser_PendingImplicitDeclCount = __Parser_PendingImplicitDeclCount + 1
    IF __Parser_PendingImplicitDeclCount > UBOUND(__Parser_PendingImplicitDecls) THEN
        REDIM _PRESERVE __Parser_PendingImplicitDecls(0 TO UBOUND(__Parser_PendingImplicitDecls) + 32) AS LONG
    END IF
    __Parser_PendingImplicitDecls(__Parser_PendingImplicitDeclCount) = declNode
END SUB

SUB __Parser_RecordImplicitScalarDecl (storedName AS STRING, fileName AS STRING, lineNumber AS LONG)
    DIM declNode AS LONG: declNode = Parser_NewNode(PARSER_NODE_TYPE_DIM, storedName, fileName, lineNumber)
    __Parser_AddPendingImplicitDecl declNode
END SUB

SUB __Parser_RecordImplicitArrayDecl (symIdx AS LONG, storedName AS STRING, fileName AS STRING, lineNumber AS LONG, dimensionCount AS LONG)
    DIM declNode AS LONG: declNode = Parser_NewNode(PARSER_NODE_TYPE_DIM, storedName, fileName, lineNumber)
    DIM dimension AS LONG
    FOR dimension = 1 TO dimensionCount
        DIM rangeNode AS LONG: rangeNode = Parser_NewNode(PARSER_NODE_TYPE_RANGE, "", fileName, lineNumber)
        DIM lowerNode AS LONG: lowerNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, LTRIM$(STR$(__Parser_ArrayBase)), fileName, lineNumber)
        DIM upperNode AS LONG: upperNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "10", fileName, lineNumber)
        Parser_AddChild rangeNode, lowerNode
        Parser_AddChild rangeNode, upperNode
        Parser_AddChild declNode, rangeNode
    NEXT

    __Parser_RegisterArrayMetadata symIdx, Parser_Nodes(declNode).firstChild, _FALSE, Symbols_Symbols(symIdx).fixedStringLength, Symbols_Symbols(symIdx).bitLength
    __Parser_AddPendingImplicitDecl declNode
END SUB

FUNCTION __Parser_WrapPendingImplicitDecls& (stmtNode AS LONG, fileName AS STRING, lineNumber AS LONG)
    IF __Parser_PendingImplicitDeclCount = 0 THEN
        __Parser_WrapPendingImplicitDecls = stmtNode
        EXIT FUNCTION
    END IF

    DIM blockNode AS LONG: blockNode = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "IMPLICIT_DECLS", fileName, lineNumber)
    DIM i AS LONG
    FOR i = 1 TO __Parser_PendingImplicitDeclCount
        Parser_AddChild blockNode, __Parser_PendingImplicitDecls(i)
    NEXT
    IF stmtNode <> 0 THEN Parser_AddChild blockNode, stmtNode

    __Parser_ClearPendingImplicitDecls
    __Parser_WrapPendingImplicitDecls = blockNode
END FUNCTION

SUB __Parser_PushPendingImplicitDecls
    __Parser_PendingImplicitSaveDepth = __Parser_PendingImplicitSaveDepth + 1
    IF __Parser_PendingImplicitSaveDepth > UBOUND(__Parser_PendingImplicitSavedCounts) THEN
        __Parser_ReportError "Implicit declaration stack overflow", __Parser_CurrentToken
    END IF

    __Parser_PendingImplicitSavedCounts(__Parser_PendingImplicitSaveDepth) = __Parser_PendingImplicitDeclCount
    DIM i AS LONG
    FOR i = 1 TO __Parser_PendingImplicitDeclCount
        __Parser_PendingImplicitSavedNodes(__Parser_PendingImplicitSaveDepth, i) = __Parser_PendingImplicitDecls(i)
    NEXT
END SUB

SUB __Parser_PopPendingImplicitDecls
    IF __Parser_PendingImplicitSaveDepth = 0 THEN EXIT SUB

    DIM savedCount AS LONG: savedCount = __Parser_PendingImplicitSavedCounts(__Parser_PendingImplicitSaveDepth)
    DIM i AS LONG
    FOR i = 1 TO savedCount
        __Parser_AddPendingImplicitDecl __Parser_PendingImplicitSavedNodes(__Parser_PendingImplicitSaveDepth, i)
    NEXT
    __Parser_PendingImplicitSaveDepth = __Parser_PendingImplicitSaveDepth - 1
END SUB

FUNCTION __Parser_ParseBareType%% ()
    DIM startToken AS LONG: startToken = __Parser_CurrentToken
    DIM isUnsigned AS _BYTE: isUnsigned = _FALSE

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "_UNSIGNED" THEN
        isUnsigned = _TRUE
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        DIM keywordText AS STRING: keywordText = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        SELECT CASE keywordText
            CASE "_BIT"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_UBIT, SYMBOLS_TYPE_BIT)
                EXIT FUNCTION
            CASE "_BYTE"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_BYTE)
                EXIT FUNCTION
            CASE "INTEGER"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_INTEGER)
                EXIT FUNCTION
            CASE "LONG"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_LONG)
                EXIT FUNCTION
            CASE "_INTEGER64"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_INTEGER64)
                EXIT FUNCTION
            CASE "_OFFSET"
                __Parser_ParseBareType = _IIF(isUnsigned, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_OFFSET)
                EXIT FUNCTION
            CASE "SINGLE"
                IF NOT isUnsigned THEN
                    __Parser_ParseBareType = SYMBOLS_TYPE_SINGLE
                    EXIT FUNCTION
                END IF
            CASE "DOUBLE"
                IF NOT isUnsigned THEN
                    __Parser_ParseBareType = SYMBOLS_TYPE_DOUBLE
                    EXIT FUNCTION
                END IF
            CASE "_FLOAT"
                IF NOT isUnsigned THEN
                    __Parser_ParseBareType = SYMBOLS_TYPE_FLOAT
                    EXIT FUNCTION
                END IF
            CASE "STRING"
                IF NOT isUnsigned THEN
                    __Parser_ParseBareType = SYMBOLS_TYPE_STRING
                    EXIT FUNCTION
                END IF
            CASE "_MEM"
                IF NOT isUnsigned THEN
                    __Parser_ParseBareType = SYMBOLS_TYPE_MEM
                    EXIT FUNCTION
                END IF
        END SELECT
    END IF

    __Parser_CurrentToken = startToken
    __Parser_ParseBareType = SYMBOLS_TYPE_UNKNOWN
END FUNCTION

FUNCTION __Parser_ParseTypeRuleLetter$ ()
    IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        DIM letterText AS STRING: letterText = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
        IF LEN(letterText) = 1 _ANDALSO ASC(letterText) >= __ASCII_UPPER_A _ANDALSO ASC(letterText) <= __ASCII_UPPER_Z THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            __Parser_ParseTypeRuleLetter = letterText
            EXIT FUNCTION
        END IF
    END IF

    __Parser_ParseTypeRuleLetter = ""
END FUNCTION

SUB __Parser_ApplyTypeRuleRange (startLetter AS STRING, endLetter AS STRING, dataType AS LONG)
    DIM startCode AS LONG: startCode = ASC(startLetter)
    DIM endCode AS LONG: endCode = ASC(endLetter)
    IF startCode > endCode THEN SWAP startCode, endCode

    DIM letterCode AS LONG
    FOR letterCode = startCode TO endCode
        __Parser_DefaultTypeByLetter(letterCode) = dataType
    NEXT
END SUB

FUNCTION __Parser_GetTypeDisplayName$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_STRING
            __Parser_GetTypeDisplayName = "STRING"
        CASE SYMBOLS_TYPE_BYTE
            __Parser_GetTypeDisplayName = "_BYTE"
        CASE SYMBOLS_TYPE_INTEGER
            __Parser_GetTypeDisplayName = "INTEGER"
        CASE SYMBOLS_TYPE_LONG
            __Parser_GetTypeDisplayName = "LONG"
        CASE SYMBOLS_TYPE_INTEGER64
            __Parser_GetTypeDisplayName = "_INTEGER64"
        CASE SYMBOLS_TYPE_SINGLE
            __Parser_GetTypeDisplayName = "SINGLE"
        CASE SYMBOLS_TYPE_DOUBLE
            __Parser_GetTypeDisplayName = "DOUBLE"
        CASE SYMBOLS_TYPE_FLOAT
            __Parser_GetTypeDisplayName = "_FLOAT"
        CASE SYMBOLS_TYPE_UBYTE
            __Parser_GetTypeDisplayName = "_UNSIGNED _BYTE"
        CASE SYMBOLS_TYPE_UINTEGER
            __Parser_GetTypeDisplayName = "_UNSIGNED INTEGER"
        CASE SYMBOLS_TYPE_ULONG
            __Parser_GetTypeDisplayName = "_UNSIGNED LONG"
        CASE SYMBOLS_TYPE_UINTEGER64
            __Parser_GetTypeDisplayName = "_UNSIGNED _INTEGER64"
        CASE SYMBOLS_TYPE_OFFSET
            __Parser_GetTypeDisplayName = "_OFFSET"
        CASE SYMBOLS_TYPE_UOFFSET
            __Parser_GetTypeDisplayName = "_UNSIGNED _OFFSET"
        CASE SYMBOLS_TYPE_MEM
            __Parser_GetTypeDisplayName = "_MEM"
        CASE SYMBOLS_TYPE_BIT
            __Parser_GetTypeDisplayName = "_BIT"
        CASE SYMBOLS_TYPE_UBIT
            __Parser_GetTypeDisplayName = "_UNSIGNED _BIT"
        CASE ELSE
            __Parser_GetTypeDisplayName = "SINGLE"
    END SELECT
END FUNCTION

SUB __Parser_ParseTypeRuleStatement (dataType AS LONG)
    DO
        DIM startLetter AS STRING: startLetter = __Parser_ParseTypeRuleLetter
        IF LEN(startLetter) = 0 THEN
            __Parser_ReportError "Expected letter or letter range", __Parser_CurrentToken
        END IF

        DIM endLetter AS STRING: endLetter = startLetter
        IF (__Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL)) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "-" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            endLetter = __Parser_ParseTypeRuleLetter
            IF LEN(endLetter) = 0 THEN
                __Parser_ReportError "Expected letter after '-'", __Parser_CurrentToken
            END IF
        END IF

        __Parser_ApplyTypeRuleRange startLetter, endLetter, dataType

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            EXIT DO
        END IF
    LOOP
END SUB

FUNCTION __Parser_GetTypeLiteralNodeType%% (nodeIdx AS LONG)
    IF nodeIdx <> 0 THEN
        IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_TYPE_LITERAL THEN
            __Parser_GetTypeLiteralNodeType = VAL(Parser_Nodes(nodeIdx).value)
            EXIT FUNCTION
        END IF
    END IF

    __Parser_GetTypeLiteralNodeType = SYMBOLS_TYPE_UNKNOWN
END FUNCTION

FUNCTION __Parser_GetValCallType%% (nodeIdx AS LONG)
    __Parser_GetValCallType = SYMBOLS_TYPE_DOUBLE

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling

    DIM targetType AS LONG: targetType = __Parser_GetTypeLiteralNodeType(secondArg)
    IF targetType <> SYMBOLS_TYPE_UNKNOWN THEN
        __Parser_GetValCallType = targetType
    END IF
END FUNCTION

FUNCTION __Parser_GetCastCallType%% (nodeIdx AS LONG)
    __Parser_GetCastCallType = SYMBOLS_TYPE_UNKNOWN

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM targetType AS LONG: targetType = __Parser_GetTypeLiteralNodeType(firstArg)
    IF targetType <> SYMBOLS_TYPE_UNKNOWN THEN
        __Parser_GetCastCallType = targetType
    END IF
END FUNCTION

FUNCTION __Parser_GetUnaryCallType%% (nodeIdx AS LONG)
    __Parser_GetUnaryCallType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    IF firstArg <> 0 THEN
        __Parser_GetUnaryCallType = Parser_GetNodeType(firstArg)
    END IF
END FUNCTION

FUNCTION __Parser_GetMinMaxCallType%% (nodeIdx AS LONG)
    DIM currentType AS LONG: currentType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling

    IF firstArg <> 0 THEN
        currentType = Parser_GetNodeType(firstArg)
    END IF
    IF secondArg <> 0 THEN
        currentType = __Parser_GetPromotedNumericType(currentType, Parser_GetNodeType(secondArg))
    END IF
    __Parser_GetMinMaxCallType = currentType
END FUNCTION

FUNCTION __Parser_GetClampCallType%% (nodeIdx AS LONG)
    DIM currentType AS LONG: currentType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    DIM thirdArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling
    IF secondArg <> 0 THEN thirdArg = Parser_Nodes(secondArg).nextSibling

    IF firstArg <> 0 THEN
        currentType = Parser_GetNodeType(firstArg)
    END IF
    IF secondArg <> 0 THEN
        currentType = __Parser_GetPromotedNumericType(currentType, Parser_GetNodeType(secondArg))
    END IF
    IF thirdArg <> 0 THEN
        currentType = __Parser_GetPromotedNumericType(currentType, Parser_GetNodeType(thirdArg))
    END IF
    __Parser_GetClampCallType = currentType
END FUNCTION

FUNCTION __Parser_ResolveIdentifierName$ (nameWithSuffix AS STRING)
    DIM plainIdx AS LONG: plainIdx = __Parser_GetPlainBindingIdx(nameWithSuffix)
    IF plainIdx <> 0 THEN
        __Parser_ResolveIdentifierName = Symbols_Symbols(plainIdx).name
        EXIT FUNCTION
    END IF

    DIM constIdx AS LONG: constIdx = __Parser_GetMatchingConstIdx(nameWithSuffix)
    IF constIdx <> 0 THEN
        __Parser_ResolveIdentifierName = Symbols_Symbols(constIdx).name
        EXIT FUNCTION
    END IF

    DIM resolvedType AS LONG: resolvedType = __Parser_GetNameTypeFromSuffix(nameWithSuffix)
    DIM localTypedName AS STRING: localTypedName = __Parser_GetTypedStoredName(nameWithSuffix, resolvedType, _TRUE)
    DIM localTypedIdx AS LONG: localTypedIdx = Symbols_GetIdx(localTypedName)
    IF localTypedIdx <> 0 THEN
        __Parser_ResolveIdentifierName = Symbols_Symbols(localTypedIdx).name
        EXIT FUNCTION
    END IF

    DIM globalTypedName AS STRING: globalTypedName = __Parser_GetTypedStoredName(nameWithSuffix, resolvedType, _FALSE)
    DIM globalTypedIdx AS LONG: globalTypedIdx = Symbols_GetIdx(globalTypedName)
    DIM defaultTypedName AS STRING: defaultTypedName = globalTypedName
    IF __Parser_UseScopedLocalStorage(_FALSE) THEN defaultTypedName = localTypedName

    IF globalTypedIdx <> 0 _ANDALSO __Parser_IsOuterSymbolVisible(globalTypedIdx) THEN
        __Parser_ResolveIdentifierName = Symbols_Symbols(globalTypedIdx).name
    ELSE
        __Parser_ResolveIdentifierName = defaultTypedName
    END IF
END FUNCTION

FUNCTION Parser_GetCallType%% (callName AS STRING)
    DIM normalizedName AS STRING: normalizedName = UCASE$(__Symbols_StripSuffix(callName))

    SELECT CASE normalizedName
        CASE "CHR", "LEFT", "RIGHT", "MID", "UCASE", "LCASE", "STR", "SPACE", "STRING", "TAB", "SPC", "_TOSTR", "_TRIM", "LTRIM", "RTRIM", "INKEY", "OCT", "_BIN", "_COMPILEDATE", "_COMPILETIME", "_COMPILERVERSION", "_CONNECTIONADDRESS", "_DEFLATE", "_INFLATE", "_BASE64ENCODE", "_BASE64DECODE", "MKI", "MKL", "MKS", "MKD"
            Parser_GetCallType = SYMBOLS_TYPE_STRING
        CASE "HEX"
            Parser_GetCallType = SYMBOLS_TYPE_STRING
        CASE "LEN", "INSTR", "_RED32", "_GREEN32", "_BLUE32", "_ALPHA32", "_OPENCLIENT", "_STATUSCODE", "EOF", "LOF", "_STRCMP", "_STRICMP", "_SNDOPEN"
            Parser_GetCallType = SYMBOLS_TYPE_LONG
        CASE "VAL", "TIMER", "EXP", "LOG", "SQR", "SIN", "COS", "TAN", "ATN", "_PI", "_HUE32", "_SATURATION32", "_BRIGHTNESS32", "_SNDLEN"
            Parser_GetCallType = SYMBOLS_TYPE_DOUBLE
        CASE "_RGB32", "_RGBA32", "_HSB32", "_HSBA32"
            Parser_GetCallType = SYMBOLS_TYPE_ULONG
        CASE "CINT"
            Parser_GetCallType = SYMBOLS_TYPE_INTEGER
        CASE "LBOUND", "UBOUND"
            Parser_GetCallType = SYMBOLS_TYPE_OFFSET
        CASE "_OFFSET"
            Parser_GetCallType = SYMBOLS_TYPE_OFFSET
        CASE "_MEM", "_MEMIMAGE", "_MEMNEW", "_MEMSOUND"
            Parser_GetCallType = SYMBOLS_TYPE_MEM
        CASE ELSE
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(normalizedName)
            IF symIdx <> 0 THEN
                Parser_GetCallType = Symbols_Symbols(symIdx).dataType
            ELSE
                Parser_GetCallType = SYMBOLS_TYPE_SINGLE
            END IF
    END SELECT
END FUNCTION

FUNCTION __Parser_GetUDTMemberType%% (udtName AS STRING, memberName AS STRING)
    DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(udtName)
    IF uIdx <> 0 THEN
        DIM i AS LONG
        FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            IF UCASE$(Symbols_UDTMembers(i).name) = UCASE$(memberName) THEN
                __Parser_GetUDTMemberType = Symbols_UDTMembers(i).dataType
                EXIT FUNCTION
            END IF
        NEXT
    END IF

    __Parser_GetUDTMemberType = SYMBOLS_TYPE_LONG
END FUNCTION

FUNCTION __Parser_GetNodeUDTName$ (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __Parser_GetNodeUDTName = ""
        EXIT FUNCTION
    END IF

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 THEN
                __Parser_GetNodeUDTName = Symbols_Symbols(symIdx).udtName
            ELSE
                __Parser_GetNodeUDTName = ""
            END IF

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __Parser_GetNodeUDTName(node.firstChild)
            DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(parentUDT)
            IF uIdx <> 0 THEN
                DIM i AS LONG
                FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
                    IF UCASE$(Symbols_UDTMembers(i).name) = UCASE$(node.value) THEN
                        __Parser_GetNodeUDTName = Symbols_UDTMembers(i).udtName
                        EXIT FUNCTION
                    END IF
                NEXT
            END IF
            __Parser_GetNodeUDTName = ""

        CASE PARSER_NODE_TYPE_CALL
            __Parser_GetNodeUDTName = Symbols_GetBuiltinUDTName(Parser_GetCallType(node.value))

        CASE ELSE
            __Parser_GetNodeUDTName = ""
    END SELECT
END FUNCTION

FUNCTION Parser_GetNodeType%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        Parser_GetNodeType = SYMBOLS_TYPE_UNKNOWN
        EXIT FUNCTION
    END IF
    
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_STRING_LITERAL
            Parser_GetNodeType = SYMBOLS_TYPE_STRING
            
        CASE PARSER_NODE_TYPE_NUMBER_LITERAL
            Parser_GetNodeType = Symbols_GetNumberLiteralType(node.value)

        CASE PARSER_NODE_TYPE_TYPE_LITERAL
            Parser_GetNodeType = VAL(node.value)
            
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 THEN
                Parser_GetNodeType = Symbols_Symbols(symIdx).dataType
            ELSE
                Parser_GetNodeType = SYMBOLS_TYPE_SINGLE
            END IF

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __Parser_GetNodeUDTName(node.firstChild)
            IF LEN(parentUDT) > 0 THEN
                Parser_GetNodeType = __Parser_GetUDTMemberType(parentUDT, node.value)
            ELSE
                Parser_GetNodeType = SYMBOLS_TYPE_SINGLE
            END IF
            
        CASE PARSER_NODE_TYPE_BINARY_OP
            DIM leftType AS LONG: leftType = Parser_GetNodeType(node.firstChild)
            IF node.value = "+" THEN
                IF leftType = SYMBOLS_TYPE_STRING THEN
                    Parser_GetNodeType = SYMBOLS_TYPE_STRING
                ELSE
                    Parser_GetNodeType = leftType
                END IF
            ELSEIF node.value = "/" THEN
                Parser_GetNodeType = SYMBOLS_TYPE_FLOAT
            ELSEIF node.value = "=" _ORELSE node.value = "<>" _ORELSE node.value = "<" _ORELSE node.value = ">" _ORELSE node.value = "<=" _ORELSE node.value = ">=" THEN
                Parser_GetNodeType = SYMBOLS_TYPE_LONG
            ELSE
                Parser_GetNodeType = leftType
            END IF
            
        CASE PARSER_NODE_TYPE_CALL
            IF UCASE$(node.value) = "_IIF" THEN
                DIM condIdx AS LONG: condIdx = node.firstChild
                DIM trueIdx AS LONG
                DIM falseIdx AS LONG
                IF condIdx <> 0 THEN trueIdx = Parser_Nodes(condIdx).nextSibling
                IF trueIdx <> 0 THEN falseIdx = Parser_Nodes(trueIdx).nextSibling

                DIM trueType AS LONG: trueType = Parser_GetNodeType(trueIdx)
                DIM falseType AS LONG: falseType = Parser_GetNodeType(falseIdx)

                IF trueType = SYMBOLS_TYPE_STRING _ANDALSO falseType = SYMBOLS_TYPE_STRING THEN
                    Parser_GetNodeType = SYMBOLS_TYPE_STRING
                ELSE
                    Parser_GetNodeType = __Parser_GetPromotedNumericType(trueType, falseType)
                END IF
            ELSEIF UCASE$(node.value) = "VAL" THEN
                Parser_GetNodeType = __Parser_GetValCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_CAST" THEN
                Parser_GetNodeType = __Parser_GetCastCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_MIN" _ORELSE UCASE$(node.value) = "_MAX" THEN
                Parser_GetNodeType = __Parser_GetMinMaxCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_CLAMP" THEN
                Parser_GetNodeType = __Parser_GetClampCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "INT" _ORELSE UCASE$(node.value) = "FIX" THEN
                Parser_GetNodeType = __Parser_GetUnaryCallType(nodeIdx)
            ELSE
                Parser_GetNodeType = Parser_GetCallType(node.value)
            END IF

        CASE PARSER_NODE_TYPE_UNARY_OP
            Parser_GetNodeType = Parser_GetNodeType(node.firstChild)
             
        CASE ELSE
            Parser_GetNodeType = SYMBOLS_TYPE_UNKNOWN
    END SELECT
END FUNCTION

FUNCTION __Parser_IsBitAlignedNode%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __Parser_IsBitAlignedNode = _FALSE
        EXIT FUNCTION
    END IF

    IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_TYPE_LITERAL THEN
        __Parser_IsBitAlignedNode = _FALSE
        EXIT FUNCTION
    END IF

    __Parser_IsBitAlignedNode = Symbols_IsBitType(Parser_GetNodeType(nodeIdx))
END FUNCTION

FUNCTION __Parser_IsBitArrayNode%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __Parser_IsBitArrayNode = _FALSE
        EXIT FUNCTION
    END IF

    IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS THEN
        DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
        IF symIdx <> 0 _ANDALSO Symbols_IsBitType(Symbols_Symbols(symIdx).dataType) THEN
            __Parser_IsBitArrayNode = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    __Parser_IsBitArrayNode = _FALSE
END FUNCTION

FUNCTION __Parser_IsInputTargetNode%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN EXIT FUNCTION

    SELECT CASE Parser_Nodes(nodeIdx).nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx = 0 THEN
                __Parser_IsInputTargetNode = _TRUE
            ELSE
                __Parser_IsInputTargetNode = (NOT Symbols_Symbols(symIdx).isArray) _ANDALSO (NOT Symbols_Symbols(symIdx).isProcedure) _ANDALSO (NOT Symbols_Symbols(symIdx).isConstant)
            END IF

        CASE PARSER_NODE_TYPE_ARRAY_ACCESS
            __Parser_IsInputTargetNode = (Parser_Nodes(nodeIdx).firstChild <> 0)

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            __Parser_IsInputTargetNode = __Parser_IsInputTargetNode(Parser_Nodes(nodeIdx).firstChild)

        CASE ELSE
            __Parser_IsInputTargetNode = _FALSE
    END SELECT
END FUNCTION

FUNCTION __Parser_IsGetTargetNode%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN EXIT FUNCTION

    SELECT CASE Parser_Nodes(nodeIdx).nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx = 0 THEN
                __Parser_IsGetTargetNode = _TRUE
            ELSE
                __Parser_IsGetTargetNode = (NOT Symbols_Symbols(symIdx).isProcedure) _ANDALSO (NOT Symbols_Symbols(symIdx).isConstant)
            END IF

        CASE PARSER_NODE_TYPE_ARRAY_ACCESS
            __Parser_IsGetTargetNode = _TRUE

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            __Parser_IsGetTargetNode = __Parser_IsGetTargetNode(Parser_Nodes(nodeIdx).firstChild)

        CASE ELSE
            __Parser_IsGetTargetNode = _FALSE
    END SELECT
END FUNCTION

FUNCTION __Parser_IsGraphicsGetStart%% (tokenIdx AS LONG)
    DIM depth AS LONG
    DIM pairIdx AS LONG: pairIdx = tokenIdx
    DIM hasComma AS _BYTE

    IF pairIdx > Lexer_TokenCount THEN EXIT FUNCTION

    IF Lexer_Tokens(pairIdx).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(pairIdx).value) = "STEP" THEN
        __Parser_IsGraphicsGetStart = _TRUE
        EXIT FUNCTION
    END IF

    IF NOT (Lexer_Tokens(pairIdx).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(pairIdx).value = "(") THEN EXIT FUNCTION

    DO WHILE pairIdx <= Lexer_TokenCount
        IF Lexer_Tokens(pairIdx).tokenType = LEXER_TOKEN_TYPE_SYMBOL THEN
            SELECT CASE Lexer_Tokens(pairIdx).value
                CASE "("
                    depth = depth + 1

                CASE ")"
                    depth = depth - 1
                    IF depth = 0 THEN EXIT DO

                CASE ","
                    IF depth = 1 THEN hasComma = _TRUE
            END SELECT
        END IF
        pairIdx = pairIdx + 1
    LOOP

    IF depth <> 0 _ORELSE NOT hasComma THEN EXIT FUNCTION
    pairIdx = pairIdx + 1

    __Parser_IsGraphicsGetStart = (pairIdx <= Lexer_TokenCount _ANDALSO (Lexer_Tokens(pairIdx).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ORELSE Lexer_Tokens(pairIdx).tokenType = LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(pairIdx).value = "-")
END FUNCTION

SUB __Parser_ValidateBitRestrictedCall (callNode AS LONG, tokenIdx AS LONG)
    IF callNode = 0 THEN EXIT SUB

    DIM callName AS STRING: callName = UCASE$(Parser_Nodes(callNode).value)
    DIM firstArg AS LONG: firstArg = Parser_Nodes(callNode).firstChild
    DIM secondArg AS LONG
    DIM thirdArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling
    IF secondArg <> 0 THEN thirdArg = Parser_Nodes(secondArg).nextSibling

    SELECT CASE callName
        CASE "LEN"
            IF __Parser_IsBitAlignedNode(firstArg) THEN
                __Parser_ReportError "Variable/element cannot be _BIT aligned", tokenIdx
            END IF

        CASE "_OFFSET"
            IF __Parser_IsBitArrayNode(firstArg) THEN
                __Parser_ReportError "_OFFSET cannot reference _BIT type arrays", tokenIdx
            ELSEIF __Parser_IsBitAlignedNode(firstArg) THEN
                __Parser_ReportError "Variable/element cannot be _BIT aligned", tokenIdx
            END IF

        CASE "_MEM"
            IF secondArg = 0 _ANDALSO __Parser_IsBitAlignedNode(firstArg) THEN
                __Parser_ReportError "Variable/element cannot be _BIT aligned", tokenIdx
            END IF

        CASE "_MEMGET"
            IF __Parser_IsBitAlignedNode(thirdArg) THEN
                __Parser_ReportError "_BIT TYPE unsupported", tokenIdx
            END IF
    END SELECT
END SUB

FUNCTION __Parser_ParsePrimary&
    IF __Parser_Match(LEXER_TOKEN_TYPE_STRING_LITERAL) THEN
        DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        __Parser_ParsePrimary = Parser_NewNode(PARSER_NODE_TYPE_STRING_LITERAL, t.value, t.fileName, t.lineNumber)
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) THEN
        DIM tn AS Lexer_Token: tn = Lexer_Tokens(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        __Parser_ParsePrimary = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, tn.value, tn.fileName, tn.lineNumber)
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        DIM ti AS Lexer_Token: ti = Lexer_Tokens(__Parser_CurrentToken)
        DIM callTokenIdx AS LONG: callTokenIdx = __Parser_CurrentToken
        DIM rawName AS STRING
        IF ti.tokenType = LEXER_TOKEN_TYPE_IDENTIFIER THEN
            rawName = __Parser_ReadDottedName(_TRUE, _FALSE)
        ELSE
            rawName = ti.value
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
        DIM resolvedName AS STRING: resolvedName = __Parser_ResolveIdentifierName(rawName)
        DIM resolvedNameUpper AS STRING: resolvedNameUpper = UCASE$(resolvedName)
        DIM resolvedSymIdx AS LONG: resolvedSymIdx = Symbols_GetIdx(resolvedName)
         
        DIM baseNode AS LONG
        ' Check for function call or array access
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM nodeType AS LONG: nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM allowCall AS _BYTE: allowCall = (ti.tokenType = LEXER_TOKEN_TYPE_KEYWORD) _ORELSE __Parser_IsKnownProcedureName(rawName)
            IF resolvedSymIdx <> 0 _ANDALSO Symbols_Symbols(resolvedSymIdx).isProcedure THEN
                allowCall = _TRUE
            END IF
            IF allowCall THEN
                nodeType = PARSER_NODE_TYPE_CALL
                IF resolvedSymIdx = 0 _ORELSE NOT Symbols_Symbols(resolvedSymIdx).isProcedure THEN
                    resolvedName = __Symbols_EncodeDots(__Symbols_StripSuffix(rawName))
                    resolvedNameUpper = UCASE$(resolvedName)
                    resolvedSymIdx = 0
                END IF
            ELSEIF resolvedSymIdx = 0 _ANDALSO __Parser_OptionExplicitArray THEN
                __Parser_ReportError "Array '" + rawName + "' (" + __Parser_GetTypeDisplayName(__Parser_GetNameTypeFromSuffix(rawName)) + ") not defined", __Parser_CurrentToken - 1
            END IF

            DIM callNode AS LONG: callNode = Parser_NewNode(nodeType, resolvedName, ti.fileName, ti.lineNumber)
            Parser_Nodes(callNode).rawValue = rawName
            DIM argPosition AS LONG: argPosition = 1
            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    EXIT WHILE
                END IF
                DIM startArgT AS LONG: startArgT = __Parser_CurrentToken
                DIM arg AS LONG: arg = 0
                IF nodeType = PARSER_NODE_TYPE_CALL _ANDALSO ((resolvedNameUpper = "VAL" _ANDALSO argPosition = 2) _ORELSE (resolvedNameUpper = "_CAST" _ANDALSO argPosition = 1) _ORELSE (resolvedNameUpper = "LEN" _ANDALSO argPosition = 1)) THEN
                    arg = __Parser_ParseTypeLiteralArgument(ti.fileName, ti.lineNumber)
                    IF arg = 0 THEN arg = __Parser_ParseExpression
                ELSE
                    arg = __Parser_ParseExpression
                END IF
                IF arg <> 0 THEN Parser_AddChild callNode, arg
                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSEIF __Parser_CurrentToken = startArgT THEN
                    ' Safety advance
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                END IF
                argPosition = argPosition + 1
            WEND
            IF nodeType = PARSER_NODE_TYPE_CALL THEN
                __Parser_ValidateBitRestrictedCall callNode, callTokenIdx
            END IF
            IF nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS _ANDALSO resolvedSymIdx = 0 THEN
                __Parser_ValidateIdentifierName rawName, ti.fileName, callTokenIdx, "Invalid variable name"
                DIM implicitArrayType AS LONG: implicitArrayType = __Parser_GetNameTypeFromSuffix(rawName)
                resolvedName = __Parser_GetTypedStoredName(rawName, implicitArrayType, __Parser_UseScopedLocalStorage(_FALSE))
                Parser_Nodes(callNode).value = resolvedName
                resolvedSymIdx = Symbols_GetIdx(resolvedName)
                IF resolvedSymIdx = 0 THEN
                    resolvedSymIdx = Symbols_Add(resolvedName, implicitArrayType, _FALSE, LEN(__Parser_CurrentProcedure) = 0)
                    Symbols_Symbols(resolvedSymIdx).bindPlainName = _FALSE
                    Symbols_Symbols(resolvedSymIdx).udtName = Symbols_GetBuiltinUDTName(implicitArrayType)
                    IF Symbols_IsBitType(implicitArrayType) THEN Symbols_Symbols(resolvedSymIdx).bitLength = 1
                    DIM implicitArrayArgCount AS LONG
                    DIM implicitArrayArg AS LONG: implicitArrayArg = Parser_Nodes(callNode).firstChild
                    WHILE implicitArrayArg <> 0
                        implicitArrayArgCount = implicitArrayArgCount + 1
                        implicitArrayArg = Parser_Nodes(implicitArrayArg).nextSibling
                    WEND
                    __Parser_RecordImplicitArrayDecl resolvedSymIdx, resolvedName, ti.fileName, ti.lineNumber, implicitArrayArgCount
                END IF
            END IF
            baseNode = callNode
        ELSEIF ti.tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO __Parser_IsZeroArgFunction(rawName) THEN
            baseNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, rawName, ti.fileName, ti.lineNumber)
            Parser_Nodes(baseNode).rawValue = rawName
        ELSE
            IF ti.tokenType = LEXER_TOKEN_TYPE_IDENTIFIER _ANDALSO resolvedSymIdx = 0 THEN
                IF __Parser_IsKnownProcedureName(rawName) THEN
                    resolvedName = __Symbols_EncodeDots(__Symbols_StripSuffix(rawName))
                ELSE
                    __Parser_ValidateIdentifierName rawName, ti.fileName, callTokenIdx, "Invalid variable name"
                    IF __Parser_OptionExplicit THEN
                        __Parser_ReportError "Variable '" + rawName + "' (" + __Parser_GetTypeDisplayName(__Parser_GetNameTypeFromSuffix(rawName)) + ") not defined", __Parser_CurrentToken - 1
                    END IF

                    DIM implicitType AS LONG: implicitType = __Parser_GetNameTypeFromSuffix(rawName)
                    resolvedName = __Parser_GetTypedStoredName(rawName, implicitType, __Parser_UseScopedLocalStorage(_FALSE))
                    resolvedSymIdx = Symbols_GetIdx(resolvedName)
                    IF resolvedSymIdx = 0 THEN
                        resolvedSymIdx = Symbols_Add(resolvedName, implicitType, _FALSE, LEN(__Parser_CurrentProcedure) = 0)
                        Symbols_Symbols(resolvedSymIdx).bindPlainName = _FALSE
                        Symbols_Symbols(resolvedSymIdx).udtName = Symbols_GetBuiltinUDTName(implicitType)
                        IF Symbols_IsBitType(implicitType) THEN Symbols_Symbols(resolvedSymIdx).bitLength = 1
                        __Parser_RecordImplicitScalarDecl resolvedName, ti.fileName, ti.lineNumber
                    END IF
                END IF
            END IF
            baseNode = Parser_NewNode(PARSER_NODE_TYPE_IDENTIFIER, resolvedName, ti.fileName, ti.lineNumber)
            Parser_Nodes(baseNode).rawValue = rawName
        END IF

        ' Check for member access .
        WHILE __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "."
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                DIM mName AS STRING: mName = Lexer_Tokens(__Parser_CurrentToken).value
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                DIM memberNode AS LONG: memberNode = Parser_NewNode(PARSER_NODE_TYPE_MEMBER_ACCESS, mName, ti.fileName, ti.lineNumber)
                Parser_AddChild memberNode, baseNode
                baseNode = memberNode
            ELSE
                EXIT WHILE
            END IF
        WEND
        __Parser_ParsePrimary = baseNode
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        DIM expr AS LONG: expr = __Parser_ParseExpression
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            __Parser_ParsePrimary = expr
        ELSE
            ' Error: expected )
            __Parser_ParsePrimary = expr
        END IF
    ELSE
        __Parser_ParsePrimary = 0
    END IF
END FUNCTION

' Precedence: ^
FUNCTION __Parser_ParseExponentiation&
    DIM left AS LONG: left = __Parser_ParsePrimary
    IF left = 0 THEN
        __Parser_ParseExponentiation = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)
        DIM op AS STRING: op = Lexer_Tokens(__Parser_CurrentToken).value
        IF op = "^" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParsePrimary
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, op, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseExponentiation = left
END FUNCTION

' Precedence: Unary -, _NEGATE
FUNCTION __Parser_ParseUnary&
    IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "-" THEN
        DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        DIM right AS LONG: right = __Parser_ParseUnary
        DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_UNARY_OP, "-", t.fileName, t.lineNumber)
        Parser_AddChild node, right
        __Parser_ParseUnary = node
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "_NEGATE" THEN
        DIM t2 AS Lexer_Token: t2 = Lexer_Tokens(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        DIM right2 AS LONG: right2 = __Parser_ParseUnary
        DIM node2 AS LONG: node2 = Parser_NewNode(PARSER_NODE_TYPE_UNARY_OP, "!", t2.fileName, t2.lineNumber)
        Parser_AddChild node2, right2
        __Parser_ParseUnary = node2
    ELSE
        __Parser_ParseUnary = __Parser_ParseExponentiation
    END IF
END FUNCTION

' Precedence: *, /
FUNCTION __Parser_ParseMultiplication&
    DIM left AS LONG: left = __Parser_ParseUnary
    IF left = 0 THEN
        __Parser_ParseMultiplication = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)
        DIM op AS STRING: op = Lexer_Tokens(__Parser_CurrentToken).value
        IF op = "*" _ORELSE op = "/" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseUnary
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, op, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseMultiplication = left
END FUNCTION

' Precedence: \ (Integer division)
FUNCTION __Parser_ParseIntegerDivision&
    DIM left AS LONG: left = __Parser_ParseMultiplication
    IF left = 0 THEN
        __Parser_ParseIntegerDivision = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)
        DIM op AS STRING: op = Lexer_Tokens(__Parser_CurrentToken).value
        IF op = "\" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseMultiplication
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, op, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseIntegerDivision = left
END FUNCTION

' Precedence: MOD
FUNCTION __Parser_ParseModulo&
    DIM left AS LONG: left = __Parser_ParseIntegerDivision
    IF left = 0 THEN
        __Parser_ParseModulo = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD)
        IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "MOD" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseIntegerDivision
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, "MOD", t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseModulo = left
END FUNCTION

' Precedence: +, -
FUNCTION __Parser_ParseAddition&
    DIM left AS LONG: left = __Parser_ParseModulo
    IF left = 0 THEN
        __Parser_ParseAddition = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)
        DIM op AS STRING: op = Lexer_Tokens(__Parser_CurrentToken).value
        IF op = "+" _ORELSE op = "-" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseModulo
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, op, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseAddition = left
END FUNCTION

' Precedence: =, <>, <, >, <=, >=
FUNCTION __Parser_ParseRelational&
    DIM left AS LONG: left = __Parser_ParseAddition
    IF left = 0 THEN
        __Parser_ParseRelational = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)
        DIM op AS STRING: op = Lexer_Tokens(__Parser_CurrentToken).value
        IF op = "=" _ORELSE op = "<>" _ORELSE op = "><" _ORELSE op = "<" _ORELSE op = ">" _ORELSE op = "<=" _ORELSE op = "=<" _ORELSE op = ">=" _ORELSE op = "=>" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseAddition
            DIM normalizedOp AS STRING: normalizedOp = op
            IF op = "><" THEN
                normalizedOp = "<>"
            ELSEIF op = "=<" THEN
                normalizedOp = "<="
            ELSEIF op = "=>" THEN
                normalizedOp = ">="
            END IF
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, normalizedOp, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseRelational = left
END FUNCTION

' Precedence: NOT
FUNCTION __Parser_ParseLogicalNot&
    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "NOT" THEN
        DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        DIM right AS LONG: right = __Parser_ParseRelational
        DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_UNARY_OP, "~", t.fileName, t.lineNumber)
        Parser_AddChild node, right
        __Parser_ParseLogicalNot = node
    ELSE
        __Parser_ParseLogicalNot = __Parser_ParseRelational
    END IF
END FUNCTION

' Precedence: AND, _ANDALSO
FUNCTION __Parser_ParseLogicalAnd&
    DIM left AS LONG: left = __Parser_ParseLogicalNot
    IF left = 0 THEN
        __Parser_ParseLogicalAnd = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD)
        DIM k AS STRING: k = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
        IF k = "AND" _ORELSE k = "_ANDALSO" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseLogicalNot
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, _IIF(k = "AND", "&", "&&"), t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseLogicalAnd = left
END FUNCTION

' Precedence: OR, XOR, _ORELSE
FUNCTION __Parser_ParseLogicalOr&
    DIM left AS LONG: left = __Parser_ParseLogicalAnd
    IF left = 0 THEN
        __Parser_ParseLogicalOr = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD)
        DIM k AS STRING: k = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
        IF k = "OR" _ORELSE k = "XOR" _ORELSE k = "_ORELSE" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseLogicalAnd
            DIM opStr AS STRING
            IF k = "OR" THEN
                opStr = "|"
            ELSEIF k = "XOR" THEN
                opStr = "XOR"
            ELSE
                opStr = "||"
            END IF
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, opStr, t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseLogicalOr = left
END FUNCTION

' Precedence: EQV
FUNCTION __Parser_ParseLogicalEqv&
    DIM left AS LONG: left = __Parser_ParseLogicalOr
    IF left = 0 THEN
        __Parser_ParseLogicalEqv = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD)
        IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "EQV" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseLogicalOr
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, "EQV", t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseLogicalEqv = left
END FUNCTION

' Precedence: IMP
FUNCTION __Parser_ParseLogicalImp&
    DIM left AS LONG: left = __Parser_ParseLogicalEqv
    IF left = 0 THEN
        __Parser_ParseLogicalImp = 0
        EXIT FUNCTION
    END IF
    
    WHILE __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD)
        IF UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "IMP" THEN
            DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM right AS LONG: right = __Parser_ParseLogicalEqv
            DIM node AS LONG: node = Parser_NewNode(PARSER_NODE_TYPE_BINARY_OP, "IMP", t.fileName, t.lineNumber)
            Parser_AddChild node, left
            Parser_AddChild node, right
            left = node
        ELSE
            EXIT WHILE
        END IF
    WEND
    __Parser_ParseLogicalImp = left
END FUNCTION

' Expression is now the lowest precedence level
FUNCTION __Parser_ParseExpression&
    __Parser_ParseExpression = __Parser_ParseLogicalImp
END FUNCTION

FUNCTION __Parser_IsZeroArgFunction%% (funcName AS STRING)
    SELECT CASE UCASE$(__Symbols_StripSuffix(funcName))
        CASE "FREEFILE", "_COMPILEDATE", "_COMPILETIME", "_COMPILERVERSION", "_STARTDIR", "_CONSOLE", "RND"
            __Parser_IsZeroArgFunction = _TRUE
            EXIT FUNCTION
    END SELECT

    __Parser_IsZeroArgFunction = _FALSE
END FUNCTION

FUNCTION __Parser_PrintSepMarker$ (separatorValue AS STRING)
    IF separatorValue = ";" _ORELSE separatorValue = "," THEN
        __Parser_PrintSepMarker = separatorValue
    ELSE
        __Parser_PrintSepMarker = " "
    END IF
END FUNCTION

FUNCTION __Parser_IsStatementTerminator%% (tokenIndex AS LONG)
    IF tokenIndex > Lexer_TokenCount THEN
        __Parser_IsStatementTerminator = _TRUE
        EXIT FUNCTION
    END IF

    DIM t AS Lexer_Token: t = Lexer_Tokens(tokenIndex)
    IF t.tokenType = LEXER_TOKEN_TYPE_EOL THEN
        __Parser_IsStatementTerminator = _TRUE
    ELSEIF t.tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO t.value = ":" THEN
        __Parser_IsStatementTerminator = _TRUE
    ELSE
        __Parser_IsStatementTerminator = _FALSE
    END IF
END FUNCTION

FUNCTION __Parser_IsStatementBoundary%% (tokenIndex AS LONG)
    IF __Parser_IsStatementTerminator(tokenIndex) THEN
        __Parser_IsStatementBoundary = _TRUE
    ELSEIF __Parser_StopAtElseDepth > 0 THEN
        IF tokenIndex <= Lexer_TokenCount THEN
            IF Lexer_Tokens(tokenIndex).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(tokenIndex).value) = "ELSE" THEN
                __Parser_IsStatementBoundary = _TRUE
                EXIT FUNCTION
            END IF
        END IF
        __Parser_IsStatementBoundary = _FALSE
    ELSE
        __Parser_IsStatementBoundary = _FALSE
    END IF
END FUNCTION

FUNCTION __Parser_ConsumeStatementTerminator%% ()
    IF __Parser_IsStatementTerminator(__Parser_CurrentToken) THEN
        IF __Parser_CurrentToken <= Lexer_TokenCount THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
        __Parser_ConsumeStatementTerminator = _TRUE
    ELSE
        __Parser_ConsumeStatementTerminator = _FALSE
    END IF
END FUNCTION

FUNCTION __Parser_PreviousTokenIsEol%% ()
    IF __Parser_CurrentToken <= 1 THEN EXIT FUNCTION
    IF __Parser_CurrentToken - 1 > Lexer_TokenCount THEN EXIT FUNCTION

    __Parser_PreviousTokenIsEol = (Lexer_Tokens(__Parser_CurrentToken - 1).tokenType = LEXER_TOKEN_TYPE_EOL)
END FUNCTION

FUNCTION __Parser_ParseIfStmt& (fileName AS STRING, lineNumber AS LONG)
    DIM dummyRes AS _BYTE
    DIM ifNode AS LONG: ifNode = Parser_NewNode(PARSER_NODE_TYPE_IF, "", fileName, lineNumber)

    DIM ifCond AS LONG: ifCond = __Parser_ParseExpression
    Parser_AddChild ifNode, ifCond

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "THEN" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Consume(LEXER_TOKEN_TYPE_EOL) THEN
        DIM thenBlock AS LONG: thenBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "THEN", fileName, lineNumber)
        Parser_AddChild ifNode, thenBlock

        WHILE __Parser_CurrentToken <= Lexer_TokenCount
            DIM tk2 AS Lexer_Token: tk2 = Lexer_Tokens(__Parser_CurrentToken)
            IF tk2.tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                DIM k2 AS STRING: k2 = UCASE$(tk2.value)
                IF k2 = "ELSE" _ORELSE k2 = "ELSEIF" _ORELSE k2 = "END" THEN EXIT WHILE
            END IF

            DIM startIFT AS LONG: startIFT = __Parser_CurrentToken
            __Parser_PushPendingImplicitDecls
            __Parser_ClearPendingImplicitDecls
            DIM s2 AS LONG: s2 = __Parser_ParseStatement
            s2 = __Parser_WrapPendingImplicitDecls(s2, Lexer_Tokens(startIFT).fileName, Lexer_Tokens(startIFT).lineNumber)
            __Parser_PopPendingImplicitDecls
            IF s2 <> 0 THEN Parser_AddChild thenBlock, s2
            IF __Parser_CurrentToken = startIFT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
        WEND

        WHILE __Parser_CurrentToken <= Lexer_TokenCount
            DIM tk3 AS Lexer_Token: tk3 = Lexer_Tokens(__Parser_CurrentToken)
            IF tk3.tokenType <> LEXER_TOKEN_TYPE_KEYWORD THEN EXIT WHILE

            DIM k3 AS STRING: k3 = UCASE$(tk3.value)
            IF k3 = "ELSEIF" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                DIM elseIfBlock AS LONG: elseIfBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "ELSE", tk3.fileName, tk3.lineNumber)
                Parser_AddChild ifNode, elseIfBlock
                DIM nestedIf AS LONG: nestedIf = __Parser_ParseIfStmt(tk3.fileName, tk3.lineNumber)
                IF nestedIf <> 0 THEN Parser_AddChild elseIfBlock, nestedIf
                EXIT WHILE
            ELSEIF k3 = "ELSE" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                DIM elseBlock AS LONG: elseBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "ELSE", tk3.fileName, tk3.lineNumber)
                Parser_AddChild ifNode, elseBlock
                WHILE __Parser_CurrentToken <= Lexer_TokenCount
                    IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "END" THEN EXIT WHILE
                    DIM startELSEBT AS LONG: startELSEBT = __Parser_CurrentToken
                    __Parser_PushPendingImplicitDecls
                    __Parser_ClearPendingImplicitDecls
                    DIM s3 AS LONG: s3 = __Parser_ParseStatement
                    s3 = __Parser_WrapPendingImplicitDecls(s3, Lexer_Tokens(startELSEBT).fileName, Lexer_Tokens(startELSEBT).lineNumber)
                    __Parser_PopPendingImplicitDecls
                    IF s3 <> 0 THEN Parser_AddChild elseBlock, s3
                    IF __Parser_CurrentToken = startELSEBT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                WEND
            ELSEIF k3 = "END" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "IF" THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                END IF
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                EXIT WHILE
            ELSE
                EXIT WHILE
            END IF
        WEND
    ELSE
        DIM thenBlockS AS LONG: thenBlockS = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "THEN", fileName, lineNumber)
        Parser_AddChild ifNode, thenBlockS
        __Parser_StopAtElseDepth = __Parser_StopAtElseDepth + 1
        WHILE __Parser_CurrentToken <= Lexer_TokenCount
            IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN EXIT WHILE
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "ELSE" THEN EXIT WHILE
            DIM startThenStmtT AS LONG: startThenStmtT = __Parser_CurrentToken
            __Parser_PushPendingImplicitDecls
            __Parser_ClearPendingImplicitDecls
            DIM stmtS AS LONG: stmtS = __Parser_ParseStatement
            stmtS = __Parser_WrapPendingImplicitDecls(stmtS, fileName, lineNumber)
            __Parser_PopPendingImplicitDecls
            IF stmtS <> 0 THEN Parser_AddChild thenBlockS, stmtS
            IF __Parser_CurrentToken = startThenStmtT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_PreviousTokenIsEol THEN EXIT WHILE
        WEND
        __Parser_StopAtElseDepth = __Parser_StopAtElseDepth - 1

        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "ELSE" THEN
            DIM elseToken AS Lexer_Token: elseToken = Lexer_Tokens(__Parser_CurrentToken)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM elseBlockS AS LONG: elseBlockS = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "ELSE", elseToken.fileName, elseToken.lineNumber)
            Parser_AddChild ifNode, elseBlockS
            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                IF __Parser_IsStatementTerminator(__Parser_CurrentToken) THEN EXIT WHILE
                DIM startElseStmtT AS LONG: startElseStmtT = __Parser_CurrentToken
                __Parser_PushPendingImplicitDecls
                __Parser_ClearPendingImplicitDecls
                DIM elseStmtS AS LONG: elseStmtS = __Parser_ParseStatement
                elseStmtS = __Parser_WrapPendingImplicitDecls(elseStmtS, elseToken.fileName, elseToken.lineNumber)
                __Parser_PopPendingImplicitDecls
                IF elseStmtS <> 0 THEN Parser_AddChild elseBlockS, elseStmtS
                IF __Parser_CurrentToken = startElseStmtT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF __Parser_PreviousTokenIsEol THEN EXIT WHILE
            WEND
        END IF

        dummyRes = __Parser_ConsumeStatementTerminator
    END IF

    __Parser_ParseIfStmt = ifNode
END FUNCTION

FUNCTION __Parser_ParsePrintStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM printNode AS LONG
    DIM isFilePrint AS _BYTE

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    printNode = Parser_NewNode(PARSER_NODE_TYPE_PRINT, "NEWLINE", t.fileName, t.lineNumber)

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        isFilePrint = _TRUE
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        Parser_Nodes(printNode).nodeType = PARSER_NODE_TYPE_FILE_PRINT

        DIM fileExpr AS LONG: fileExpr = __Parser_ParseExpression
        IF fileExpr <> 0 THEN Parser_AddChild printNode, fileExpr

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_IsStatementTerminator(__Parser_CurrentToken) THEN
                Parser_Nodes(printNode).value = "NONEWLINE"
            END IF
        END IF
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "USING" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        Parser_Nodes(printNode).nodeType = _IIF(isFilePrint, PARSER_NODE_TYPE_FILE_PRINT_USING, PARSER_NODE_TYPE_PRINT_USING)

        DIM formatExpr AS LONG: formatExpr = __Parser_ParseExpression
        IF formatExpr <> 0 THEN Parser_AddChild printNode, formatExpr

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) THEN
            DIM usingSep AS STRING: usingSep = Lexer_Tokens(__Parser_CurrentToken).value
            IF usingSep = ";" _ORELSE usingSep = "," THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF __Parser_IsStatementTerminator(__Parser_CurrentToken) THEN
                    Parser_Nodes(printNode).value = "NONEWLINE"
                END IF
            END IF
        END IF
    END IF

    WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
        DIM startPT AS LONG: startPT = __Parser_CurrentToken
        DIM expr AS LONG: expr = __Parser_ParseExpression
        IF expr <> 0 THEN
            Parser_AddChild printNode, expr

            DIM separatorMarker AS STRING: separatorMarker = " "
            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) THEN
                DIM sym AS STRING: sym = Lexer_Tokens(__Parser_CurrentToken).value
                IF sym = ";" _ORELSE sym = "," THEN
                    separatorMarker = __Parser_PrintSepMarker(sym)
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    IF __Parser_IsStatementTerminator(__Parser_CurrentToken) THEN
                        Parser_Nodes(printNode).value = "NONEWLINE"
                    END IF
                END IF
            END IF
            Parser_Nodes(printNode).rawValue = Parser_Nodes(printNode).rawValue + separatorMarker
        END IF

        IF __Parser_CurrentToken = startPT THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
    WEND

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParsePrintStatement = printNode
END FUNCTION

FUNCTION __Parser_ParseWriteStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM writeNode AS LONG: writeNode = Parser_NewNode(PARSER_NODE_TYPE_WRITE, "NEWLINE", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
        DIM startWT AS LONG: startWT = __Parser_CurrentToken
        DIM expr AS LONG: expr = __Parser_ParseExpression
        IF expr <> 0 THEN Parser_AddChild writeNode, expr

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSEIF __Parser_CurrentToken = startWT THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
    WEND

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseWriteStatement = writeNode
END FUNCTION

FUNCTION __Parser_ParseOpenStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM openNode AS LONG: openNode = Parser_NewNode(PARSER_NODE_TYPE_OPEN, "", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    DIM nameExpr AS LONG: nameExpr = __Parser_ParseExpression
    IF nameExpr <> 0 THEN Parser_AddChild openNode, nameExpr

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "FOR" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
            Parser_Nodes(openNode).value = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "AS" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    DIM fileExpr AS LONG: fileExpr = __Parser_ParseExpression
    IF fileExpr <> 0 THEN Parser_AddChild openNode, fileExpr

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "LEN" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "=" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
        DIM lenExpr AS LONG: lenExpr = __Parser_ParseExpression
        IF lenExpr <> 0 THEN Parser_AddChild openNode, lenExpr
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseOpenStatement = openNode
END FUNCTION

FUNCTION __Parser_ParseCloseStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM closeNode AS LONG: closeNode = Parser_NewNode(PARSER_NODE_TYPE_CLOSE, "", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        DIM fileExpr AS LONG: fileExpr = __Parser_ParseExpression
        IF fileExpr <> 0 THEN Parser_AddChild closeNode, fileExpr
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseCloseStatement = closeNode
END FUNCTION

FUNCTION __Parser_ParseGetStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM getNode AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_IsGraphicsGetStart(__Parser_CurrentToken) THEN
        DIM graphicsGetFlags AS LONG
        DIM coordExpr AS LONG
        DIM targetExpr AS LONG

        getNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_GRAPHICS_GET, t.fileName, t.lineNumber)

        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
            graphicsGetFlags = graphicsGetFlags + 1
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(") THEN
            __Parser_ReportError "Expected (", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        coordExpr = __Parser_ParseExpression
        IF coordExpr = 0 THEN __Parser_ReportError "Expected x coordinate", __Parser_CurrentToken
        Parser_AddChild getNode, coordExpr

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        coordExpr = __Parser_ParseExpression
        IF coordExpr = 0 THEN __Parser_ReportError "Expected y coordinate", __Parser_CurrentToken
        Parser_AddChild getNode, coordExpr

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
            __Parser_ReportError "Expected )", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        IF NOT ((__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ORELSE __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR)) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "-") THEN
            __Parser_ReportError "Expected -", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
            graphicsGetFlags = graphicsGetFlags + 2
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(") THEN
            __Parser_ReportError "Expected (", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        coordExpr = __Parser_ParseExpression
        IF coordExpr = 0 THEN __Parser_ReportError "Expected x coordinate", __Parser_CurrentToken
        Parser_AddChild getNode, coordExpr

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        coordExpr = __Parser_ParseExpression
        IF coordExpr = 0 THEN __Parser_ReportError "Expected y coordinate", __Parser_CurrentToken
        Parser_AddChild getNode, coordExpr

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
            __Parser_ReportError "Expected )", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        targetExpr = __Parser_ParseExpression
        IF targetExpr = 0 THEN __Parser_ReportError "Expected target expression", __Parser_CurrentToken
        IF NOT __Parser_IsGetTargetNode(targetExpr) THEN
            __Parser_ReportError "Expected target variable", __Parser_CurrentToken
        END IF
        IF Symbols_IsBitType(Parser_GetNodeType(targetExpr)) THEN
            __Parser_ReportError "GET cannot handle _BIT targets", __Parser_CurrentToken
        END IF
        Parser_AddChild getNode, targetExpr

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            coordExpr = __Parser_ParseExpression
            IF coordExpr = 0 THEN __Parser_ReportError "Expected offscreen color", __Parser_CurrentToken
            Parser_AddChild getNode, coordExpr
        END IF

        Parser_Nodes(getNode).rawValue = _TRIM$(STR$(graphicsGetFlags))
        dummyRes = __Parser_ConsumeStatementTerminator
        __Parser_ParseGetStatement = getNode
        EXIT FUNCTION
    END IF

    getNode = Parser_NewNode(PARSER_NODE_TYPE_GET, "", t.fileName, t.lineNumber)

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    DIM fileExpr AS LONG: fileExpr = __Parser_ParseExpression
    IF fileExpr <> 0 THEN
        Parser_AddChild getNode, fileExpr
    ELSE
        __Parser_ReportError "Expected file handle expression", __Parser_CurrentToken
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    ELSE
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        targetExpr = __Parser_ParseExpression
    ELSE
        DIM posExpr AS LONG: posExpr = __Parser_ParseExpression
        IF posExpr <> 0 THEN
            Parser_AddChild getNode, posExpr
        END IF

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF

        targetExpr = __Parser_ParseExpression
    END IF

    IF targetExpr <> 0 THEN
        IF NOT __Parser_IsGetTargetNode(targetExpr) THEN
            __Parser_ReportError "Expected target variable", __Parser_CurrentToken
        END IF

        DIM targetType AS LONG: targetType = Parser_GetNodeType(targetExpr)
        IF Symbols_IsBitType(targetType) THEN
            __Parser_ReportError "GET cannot handle _BIT targets", __Parser_CurrentToken
        END IF
        Parser_AddChild getNode, targetExpr
    ELSE
        __Parser_ReportError "Expected target expression", __Parser_CurrentToken
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseGetStatement = getNode
END FUNCTION

FUNCTION __Parser_ParseLineStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM lineNode AS LONG: lineNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_GRAPHICS_LINE, t.fileName, t.lineNumber)

    DIM passed AS LONG
    DIM x1Node AS LONG
    DIM y1Node AS LONG
    DIM x2Node AS LONG
    DIM y2Node AS LONG
    DIM colorNode AS LONG
    DIM bfNode AS LONG
    DIM styleNode AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    ' Optional: [STEP] [(x1,y1)]
    DIM step1 AS _BYTE
    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
        step1 = _TRUE
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
        passed = passed OR 1
        IF step1 THEN passed = passed OR 4

        __Parser_CurrentToken = __Parser_CurrentToken + 1
        x1Node = __Parser_ParseExpression

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        y1Node = __Parser_ParseExpression

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
            __Parser_ReportError "Expected )", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    ELSE
        IF step1 THEN __Parser_ReportError "Expected (", __Parser_CurrentToken
        x1Node = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
        y1Node = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    END IF

    ' Required: -(x2,y2)
    IF (__Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "-") _ORELSE (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "-") THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    ELSE
        __Parser_ReportError "Expected -", __Parser_CurrentToken
    END IF

    DIM step2 AS _BYTE
    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
        step2 = _TRUE
        passed = passed OR 2
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(") THEN
        __Parser_ReportError "Expected (", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    x2Node = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    y2Node = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
        __Parser_ReportError "Expected )", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    colorNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    bfNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    styleNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)

    ' Optional: , [color] , [B|BF] , [style]
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
            ' Trailing comma, ignore
        ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            ' Color omitted
        ELSE
            colorNode = __Parser_ParseExpression
            passed = passed OR 8
        END IF

        ' Optional group for B/BF/style
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1

            IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                ' Trailing comma, ignore
            ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                ' Empty B/BF, style may follow
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                    styleNode = __Parser_ParseExpression
                    passed = passed OR 16
                END IF
            ELSE
                DIM optVal AS STRING: optVal = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
                IF optVal = "B" THEN
                    Parser_Nodes(bfNode).value = "1"
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSEIF optVal = "BF" THEN
                    Parser_Nodes(bfNode).value = "2"
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSE
                    __Parser_ReportError "Expected B, BF, or ,", __Parser_CurrentToken
                END IF

                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                        styleNode = __Parser_ParseExpression
                        passed = passed OR 16
                    END IF
                END IF
            END IF
        END IF
    END IF

    Parser_AddChild lineNode, x1Node
    Parser_AddChild lineNode, y1Node
    Parser_AddChild lineNode, x2Node
    Parser_AddChild lineNode, y2Node
    Parser_AddChild lineNode, colorNode
    Parser_AddChild lineNode, bfNode
    Parser_AddChild lineNode, styleNode
    Parser_Nodes(lineNode).rawValue = _TRIM$(STR$(passed))

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseLineStatement = lineNode
END FUNCTION

FUNCTION __Parser_ParseLineInputStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM varStartToken AS LONG

    ' LINE INPUT ...
    __Parser_CurrentToken = __Parser_CurrentToken + 1
    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "INPUT") THEN
        __Parser_ReportError "Expected INPUT", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    ' File form: LINE INPUT #fileNumber, stringVariable$
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        DIM fileNoNode AS LONG: fileNoNode = __Parser_ParseExpression
        IF fileNoNode = 0 THEN __Parser_ReportError "Expected file number", __Parser_CurrentToken

        IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_ReportError "Expected ,", __Parser_CurrentToken
        END IF
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        varStartToken = __Parser_CurrentToken
        DIM targetNode AS LONG: targetNode = __Parser_ParseExpression
        IF targetNode = 0 THEN __Parser_ReportError "Expected string variable", __Parser_CurrentToken
        IF NOT __Parser_IsInputTargetNode(targetNode) THEN __Parser_ReportError "Expected string variable", varStartToken
        IF Parser_GetNodeType(targetNode) <> SYMBOLS_TYPE_STRING THEN __Parser_ReportError "Expected string variable", varStartToken

        DIM fileLineNode AS LONG: fileLineNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_FILE_LINE_INPUT_STRING, t.fileName, t.lineNumber)
        Parser_AddChild fileLineNode, fileNoNode
        Parser_AddChild fileLineNode, targetNode

        dummyRes = __Parser_ConsumeStatementTerminator
        __Parser_ParseLineInputStatement = fileLineNode
        EXIT FUNCTION
    END IF

    ' Keyboard form: LINE INPUT [;] ["prompt"{,|;}] stringVariable$
    DIM newlineFlag AS LONG: newlineFlag = 1
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ";" THEN
        newlineFlag = 0
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    DIM promptNode AS LONG
    IF __Parser_Match(LEXER_TOKEN_TYPE_STRING_LITERAL) THEN
        promptNode = __Parser_ParseExpression
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO (Lexer_Tokens(__Parser_CurrentToken).value = ";" _ORELSE Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            __Parser_ReportError "Expected ; or , after LINE INPUT prompt", __Parser_CurrentToken
        END IF
    END IF

    varStartToken = __Parser_CurrentToken
    DIM varNode AS LONG: varNode = __Parser_ParseExpression
    IF varNode = 0 THEN __Parser_ReportError "Expected string variable", __Parser_CurrentToken
    IF NOT __Parser_IsInputTargetNode(varNode) THEN __Parser_ReportError "Expected string variable", varStartToken
    IF Parser_GetNodeType(varNode) <> SYMBOLS_TYPE_STRING THEN __Parser_ReportError "Expected string variable", varStartToken

    DIM lineInputNode AS LONG: lineInputNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_LINE_INPUT, t.fileName, t.lineNumber)
    Parser_Nodes(lineInputNode).rawValue = _TRIM$(STR$(newlineFlag))
    IF promptNode <> 0 THEN Parser_AddChild lineInputNode, promptNode
    Parser_AddChild lineInputNode, varNode

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseLineInputStatement = lineInputNode
END FUNCTION

FUNCTION __Parser_ParseDeclareStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        __Parser_ReportError "Expected SUB or FUNCTION after DECLARE", __Parser_CurrentToken
    END IF

    DIM declareKind AS STRING: declareKind = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
    IF declareKind = "LIBRARY" THEN
        __Parser_ReportError "DECLARE LIBRARY is not yet supported", __Parser_CurrentToken
    END IF
    IF declareKind <> "SUB" _ANDALSO declareKind <> "FUNCTION" THEN
        __Parser_ReportError "Expected SUB, FUNCTION, or LIBRARY after DECLARE", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    ' Qualified procedure name (supports dots)
    IF NOT __Parser_IsNameToken(__Parser_CurrentToken, _TRUE) THEN
        __Parser_ReportError "Expected procedure name", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1
    WHILE __Parser_CurrentToken + 1 <= Lexer_TokenCount
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." _ANDALSO __Parser_IsNameToken(__Parser_CurrentToken + 1, _TRUE) THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 2
        ELSE
            EXIT WHILE
        END IF
    WEND

    ' Optional signature - we just validate balancing and consume
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
        DIM depth AS LONG
        DO WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) THEN
                IF Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
                    depth = depth + 1
                ELSEIF Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
                    depth = depth - 1
                    IF depth = 0 THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                        EXIT DO
                    ELSEIF depth < 0 THEN
                        __Parser_ReportError "Unexpected )", __Parser_CurrentToken
                    END IF
                END IF
            END IF
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        LOOP
        IF depth <> 0 THEN
            __Parser_ReportError "Expected )", __Parser_CurrentToken
        END IF
    END IF

    ' Optional trailing type/alias info, consume remaining tokens
    WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    WEND

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseDeclareStatement = 0
END FUNCTION

FUNCTION __Parser_ParsePsetPresetStatement& (callName AS STRING)
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM psetNode AS LONG: psetNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, callName, t.fileName, t.lineNumber)

    DIM passed AS LONG
    DIM xNode AS LONG
    DIM yNode AS LONG
    DIM colorNode AS LONG: colorNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
        passed = passed OR 1
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(") THEN
        __Parser_ReportError "Expected (", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    xNode = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    yNode = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
        __Parser_ReportError "Expected )", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
            colorNode = __Parser_ParseExpression
            passed = passed OR 2
        END IF
    END IF

    Parser_AddChild psetNode, xNode
    Parser_AddChild psetNode, yNode
    Parser_AddChild psetNode, colorNode
    Parser_Nodes(psetNode).rawValue = _TRIM$(STR$(passed))

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParsePsetPresetStatement = psetNode
END FUNCTION

FUNCTION __Parser_ParseDrawStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM drawNode AS LONG: drawNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_GRAPHICS_DRAW, t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    DIM drawExpr AS LONG: drawExpr = __Parser_ParseExpression
    IF drawExpr = 0 THEN __Parser_ReportError "Expected draw string expression", __Parser_CurrentToken

    Parser_AddChild drawNode, drawExpr
    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseDrawStatement = drawNode
END FUNCTION

FUNCTION __Parser_ParseCircleStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM circleNode AS LONG: circleNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_GRAPHICS_CIRCLE, t.fileName, t.lineNumber)

    DIM passed AS LONG
    DIM xNode AS LONG
    DIM yNode AS LONG
    DIM rNode AS LONG
    DIM colorNode AS LONG: colorNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    DIM startNode AS LONG: startNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    DIM endNode AS LONG: endNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)
    DIM aspectNode AS LONG: aspectNode = Parser_NewNode(PARSER_NODE_TYPE_NUMBER_LITERAL, "0", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "STEP" THEN
        passed = passed OR 1
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(") THEN
        __Parser_ReportError "Expected (", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    xNode = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    yNode = __Parser_ParseExpression

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
        __Parser_ReportError "Expected )", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    rNode = __Parser_ParseExpression

    ' Optional group: [, color][, start, end][, aspect]
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1

        IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
            ' Trailing comma, ignore
        ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            ' Empty color, start/end may follow
        ELSE
            colorNode = __Parser_ParseExpression
            passed = passed OR 2
        END IF

        ' Optional group: , start, end
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1

            IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                ' Trailing comma, ignore
            ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                ' Empty start
            ELSE
                startNode = __Parser_ParseExpression
                passed = passed OR 4
            END IF

            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1

                IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) _ANDALSO NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
                    endNode = __Parser_ParseExpression
                    passed = passed OR 8
                END IF

                ' Optional group: , aspect
                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                        aspectNode = __Parser_ParseExpression
                        passed = passed OR 16
                    END IF
                END IF
            ELSEIF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                __Parser_ReportError "Expected ,", __Parser_CurrentToken
            END IF
        END IF
    END IF

    Parser_AddChild circleNode, xNode
    Parser_AddChild circleNode, yNode
    Parser_AddChild circleNode, rNode
    Parser_AddChild circleNode, colorNode
    Parser_AddChild circleNode, startNode
    Parser_AddChild circleNode, endNode
    Parser_AddChild circleNode, aspectNode
    Parser_Nodes(circleNode).rawValue = _TRIM$(STR$(passed))

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseCircleStatement = circleNode
END FUNCTION

FUNCTION __Parser_ParseLineNumberLabelStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM labelName AS STRING: labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
    IF LEN(labelName) = 0 THEN
        __Parser_ReportError "Invalid line label", __Parser_CurrentToken
    END IF

    __Parser_RecordLabelDefinition labelName, __Parser_CurrentToken
    __Parser_RecordDataLabelDefinition labelName, __Parser_CurrentToken
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    __Parser_ParseLineNumberLabelStatement = Parser_NewNode(PARSER_NODE_TYPE_LABEL, labelName, t.fileName, t.lineNumber)
END FUNCTION

FUNCTION __Parser_ParseLabelStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM labelName AS STRING: labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
    IF LEN(labelName) = 0 THEN
        __Parser_ReportError "Invalid label", __Parser_CurrentToken
    END IF

    __Parser_RecordLabelDefinition labelName, __Parser_CurrentToken
    __Parser_RecordDataLabelDefinition labelName, __Parser_CurrentToken
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = _CHR_COLON) THEN
        __Parser_ReportError "Expected :", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    __Parser_ParseLabelStatement = Parser_NewNode(PARSER_NODE_TYPE_LABEL, labelName, t.fileName, t.lineNumber)
END FUNCTION

FUNCTION __Parser_ParseJumpStatement& (nodeType AS LONG)
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM jumpNode AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
        __Parser_ReportError "Expected label", __Parser_CurrentToken
    END IF

    DIM labelName AS STRING: labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
    __Parser_RecordLabelReference labelName, __Parser_CurrentToken
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    jumpNode = Parser_NewNode(nodeType, labelName, t.fileName, t.lineNumber)
    IF nodeType = PARSER_NODE_TYPE_GOSUB THEN
        __Parser_GosubIdCounter = __Parser_GosubIdCounter + 1
        Parser_Nodes(jumpNode).rawValue = _TRIM$(STR$(__Parser_GosubIdCounter))
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseJumpStatement = jumpNode
END FUNCTION

FUNCTION __Parser_ParseReturnStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM returnNode AS LONG: returnNode = Parser_NewNode(PARSER_NODE_TYPE_RETURN, "", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
            __Parser_ReportError "Expected label", __Parser_CurrentToken
        END IF
        Parser_Nodes(returnNode).value = __Parser_NormalizeLabelName(__Parser_CurrentToken)
        __Parser_RecordLabelReference Parser_Nodes(returnNode).value, __Parser_CurrentToken
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseReturnStatement = returnNode
END FUNCTION

FUNCTION __Parser_ParseResumeStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM resumeNode AS LONG: resumeNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_RESUME, t.fileName, t.lineNumber)
    DIM mode AS STRING
    DIM labelName AS STRING

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        mode = "RETRY"
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "NEXT" THEN
        mode = "NEXT"
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "0" THEN
        mode = "RETRY"
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    ELSE
        IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
            __Parser_ReportError "Expected label, 0, or NEXT", __Parser_CurrentToken
        END IF
        mode = "LABEL"
        labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
        __Parser_RecordLabelReference labelName, __Parser_CurrentToken
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF LEN(labelName) > 0 THEN
        Parser_Nodes(resumeNode).rawValue = mode + "|" + labelName
    ELSE
        Parser_Nodes(resumeNode).rawValue = mode
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseResumeStatement = resumeNode
END FUNCTION

FUNCTION __Parser_ParseOnErrorStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM onErrorNode AS LONG: onErrorNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_ON_ERROR, t.fileName, t.lineNumber)
    DIM mode AS STRING
    DIM labelName AS STRING

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "ERROR") THEN
        __Parser_ReportError "Expected ERROR", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "GOTO") THEN
        __Parser_ReportError "Expected GOTO", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        __Parser_ReportError "Expected 0, _NEWHANDLER, _LASTHANDLER, or label", __Parser_CurrentToken
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        SELECT CASE UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
            CASE "_LASTHANDLER"
                mode = "LAST"
                __Parser_CurrentToken = __Parser_CurrentToken + 1

            CASE "_NEWHANDLER"
                mode = "NEW"
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
                    __Parser_ReportError "Expected label", __Parser_CurrentToken
                END IF
                labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
                IF labelName = "0" THEN __Parser_ReportError "Invalid label", __Parser_CurrentToken
                __Parser_RecordMainLabelReference labelName, __Parser_CurrentToken
                __Parser_CurrentToken = __Parser_CurrentToken + 1

        END SELECT
    END IF

    IF LEN(mode) = 0 THEN
        IF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "0" THEN
            mode = "CLEAR"
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
                __Parser_ReportError "Expected label", __Parser_CurrentToken
            END IF
            mode = "SET"
            labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
            IF labelName = "0" THEN __Parser_ReportError "Invalid label", __Parser_CurrentToken
            __Parser_RecordMainLabelReference labelName, __Parser_CurrentToken
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
    END IF

    IF LEN(labelName) > 0 THEN
        Parser_Nodes(onErrorNode).rawValue = mode + "|" + labelName
    ELSE
        Parser_Nodes(onErrorNode).rawValue = mode
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseOnErrorStatement = onErrorNode
END FUNCTION

FUNCTION __Parser_ParsePaletteStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM paletteNode AS LONG: paletteNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_PALETTE, t.fileName, t.lineNumber)
    DIM attrNode AS LONG
    DIM colorNode AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        Parser_Nodes(paletteNode).rawValue = "0"
        dummyRes = __Parser_ConsumeStatementTerminator
        __Parser_ParsePaletteStatement = paletteNode
        EXIT FUNCTION
    END IF

    attrNode = __Parser_ParseExpression
    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
        __Parser_ReportError "Expected ,", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        __Parser_ReportError "Expected expression", __Parser_CurrentToken
    END IF

    colorNode = __Parser_ParseExpression
    Parser_AddChild paletteNode, attrNode
    Parser_AddChild paletteNode, colorNode
    Parser_Nodes(paletteNode).rawValue = "3"

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParsePaletteStatement = paletteNode
END FUNCTION

FUNCTION __Parser_ParsePaletteUsingStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM paletteUsingNode AS LONG: paletteUsingNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, CALLNAME_PALETTE_USING, t.fileName, t.lineNumber)

    DIM arrayToken AS LONG
    DIM arrayNameWithSuffix AS STRING
    DIM symIdx AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "USING") THEN
        __Parser_ReportError "Expected USING", __Parser_CurrentToken
    END IF
    __Parser_CurrentToken = __Parser_CurrentToken + 1

    arrayToken = __Parser_CurrentToken
    arrayNameWithSuffix = __Parser_ReadDottedName(_FALSE, _TRUE)
    IF LEN(arrayNameWithSuffix) = 0 THEN
        __Parser_ReportError "Expected array name", arrayToken
    END IF

    ' Use ARRAY_ACCESS to represent both array references (no indices) and element access (startIndex specified).
    DIM arrayNode AS LONG: arrayNode = Parser_NewNode(PARSER_NODE_TYPE_ARRAY_ACCESS, arrayNameWithSuffix, Lexer_Tokens(arrayToken).fileName, Lexer_Tokens(arrayToken).lineNumber)

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            DIM idxExpr AS LONG: idxExpr = __Parser_ParseExpression
            IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")") THEN
                __Parser_ReportError "Expected )", __Parser_CurrentToken
            END IF
            __Parser_CurrentToken = __Parser_CurrentToken + 1

            Parser_AddChild arrayNode, idxExpr
        END IF
    END IF

    symIdx = Symbols_GetIdx(Parser_Nodes(arrayNode).value)
    IF symIdx = 0 _ORELSE Symbols_Symbols(symIdx).isArray = _FALSE THEN
        __Parser_ReportError "Expected INTEGER or LONG array", arrayToken
    END IF

    SELECT CASE Symbols_Symbols(symIdx).dataType
        CASE SYMBOLS_TYPE_INTEGER
            Parser_Nodes(paletteUsingNode).rawValue = "16"
        CASE SYMBOLS_TYPE_LONG
            Parser_Nodes(paletteUsingNode).rawValue = "32"
        CASE ELSE
            __Parser_ReportError "Expected INTEGER or LONG array", arrayToken
    END SELECT

    Parser_AddChild paletteUsingNode, arrayNode

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParsePaletteUsingStatement = paletteUsingNode
END FUNCTION

FUNCTION __Parser_ParseDataStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM dataNode AS LONG: dataNode = Parser_NewNode(PARSER_NODE_TYPE_DATA, "", t.fileName, t.lineNumber)
    DIM fieldCount AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    ' DATA with no values yields one empty field
    IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        DIM emptyField AS LONG: emptyField = Parser_NewNode(PARSER_NODE_TYPE_DATA_FIELD, "", t.fileName, t.lineNumber)
        Parser_AddChild dataNode, emptyField
        dummyRes = __Parser_ConsumeStatementTerminator
        __Parser_ParseDataStatement = dataNode
        EXIT FUNCTION
    END IF

    DO
        ' Empty field
        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            DIM emptyField2 AS LONG: emptyField2 = Parser_NewNode(PARSER_NODE_TYPE_DATA_FIELD, "", t.fileName, t.lineNumber)
            Parser_AddChild dataNode, emptyField2
            fieldCount = fieldCount + 1
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN EXIT DO
        ELSE
            DIM fieldText AS STRING
            DIM fieldStart AS LONG: fieldStart = __Parser_CurrentToken

            IF __Parser_Match(LEXER_TOKEN_TYPE_STRING_LITERAL) THEN
                ' Preserve quotes in the serialized DATA stream
                fieldText = _CHR_QUOTE + Lexer_Tokens(__Parser_CurrentToken).value + _CHR_QUOTE
                __Parser_CurrentToken = __Parser_CurrentToken + 1

                IF NOT (__Parser_IsStatementBoundary(__Parser_CurrentToken) _ORELSE (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ",")) THEN
                    __Parser_ReportError "Expected , after quoted string in DATA statement", __Parser_CurrentToken
                END IF
            ELSE
                ' Unquoted field: concatenate token text until , or end-of-statement
                WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
                    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN EXIT WHILE
                    IF __Parser_Match(LEXER_TOKEN_TYPE_STRING_LITERAL) THEN
                        __Parser_ReportError "Expected , after quoted string in DATA statement", __Parser_CurrentToken
                    END IF

                    fieldText = fieldText + Lexer_Tokens(__Parser_CurrentToken).value
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                WEND

                IF __Parser_CurrentToken = fieldStart THEN
                    __Parser_ReportError "Expected DATA value", __Parser_CurrentToken
                END IF
            END IF

            DIM fieldNode AS LONG: fieldNode = Parser_NewNode(PARSER_NODE_TYPE_DATA_FIELD, fieldText, t.fileName, t.lineNumber)
            Parser_AddChild dataNode, fieldNode
            fieldCount = fieldCount + 1

            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
                    ' Trailing comma -> empty field
                    DIM emptyField3 AS LONG: emptyField3 = Parser_NewNode(PARSER_NODE_TYPE_DATA_FIELD, "", t.fileName, t.lineNumber)
                    Parser_AddChild dataNode, emptyField3
                    fieldCount = fieldCount + 1
                    EXIT DO
                END IF
            ELSE
                EXIT DO
            END IF
        END IF
    LOOP

    IF fieldCount = 0 THEN __Parser_ReportError "Expected DATA value", __Parser_CurrentToken

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseDataStatement = dataNode
END FUNCTION

FUNCTION __Parser_ParseReadStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM readNode AS LONG: readNode = Parser_NewNode(PARSER_NODE_TYPE_READ, "", t.fileName, t.lineNumber)
    DIM varCount AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    DO
        DIM varStartToken AS LONG: varStartToken = __Parser_CurrentToken
        DIM varNode AS LONG: varNode = __Parser_ParseExpression
        IF varNode = 0 THEN
            __Parser_ReportError "Expected variable", __Parser_CurrentToken
        END IF
        IF NOT __Parser_IsInputTargetNode(varNode) THEN
            __Parser_ReportError "Expected variable", varStartToken
        END IF

        DIM varType AS LONG: varType = Parser_GetNodeType(varNode)
        IF varType = SYMBOLS_TYPE_UNKNOWN _ORELSE varType = SYMBOLS_TYPE_MEM _ORELSE varType = SYMBOLS_TYPE_UDT THEN
            __Parser_ReportError "READ only supports primitive variables", varStartToken
        END IF
        IF Symbols_IsBitType(varType) THEN
            __Parser_ReportError "READ cannot handle _BIT variables", varStartToken
        END IF

        Parser_AddChild readNode, varNode
        varCount = varCount + 1

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            EXIT DO
        END IF
    LOOP

    IF varCount = 0 THEN __Parser_ReportError "Expected variable", __Parser_CurrentToken

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseReadStatement = readNode
END FUNCTION

FUNCTION __Parser_ParseRestoreStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM restoreNode AS LONG: restoreNode = Parser_NewNode(PARSER_NODE_TYPE_RESTORE, "", t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    IF NOT __Parser_IsStatementBoundary(__Parser_CurrentToken) THEN
        IF NOT __Parser_IsLabelToken(__Parser_CurrentToken) THEN
            __Parser_ReportError "Expected label", __Parser_CurrentToken
        END IF

        DIM labelName AS STRING: labelName = __Parser_NormalizeLabelName(__Parser_CurrentToken)
        Parser_Nodes(restoreNode).value = labelName
        __Parser_RecordDataLabelReference labelName, __Parser_CurrentToken
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseRestoreStatement = restoreNode
END FUNCTION

FUNCTION __Parser_ParseInputStatement&
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM inputNode AS LONG: inputNode = Parser_NewNode(PARSER_NODE_TYPE_INPUT, "1", t.fileName, t.lineNumber)
    DIM promptNode AS LONG
    DIM promptSeparator AS STRING
    DIM varCount AS LONG

    __Parser_CurrentToken = __Parser_CurrentToken + 1
    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "#" THEN
        __Parser_ReportError "INPUT # is not yet supported", __Parser_CurrentToken
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ";" THEN
        Parser_Nodes(inputNode).value = "0"
        __Parser_CurrentToken = __Parser_CurrentToken + 1
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_STRING_LITERAL) THEN
        promptNode = __Parser_ParseExpression
        Parser_AddChild inputNode, promptNode

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO (Lexer_Tokens(__Parser_CurrentToken).value = ";" _ORELSE Lexer_Tokens(__Parser_CurrentToken).value = ",") THEN
            promptSeparator = Lexer_Tokens(__Parser_CurrentToken).value
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            __Parser_ReportError "Expected ; or , after INPUT prompt", __Parser_CurrentToken
        END IF
    END IF
    Parser_Nodes(inputNode).rawValue = promptSeparator

    DO
        DIM varStartToken AS LONG: varStartToken = __Parser_CurrentToken
        DIM varNode AS LONG: varNode = __Parser_ParseExpression
        IF varNode = 0 THEN
            __Parser_ReportError "Expected variable", __Parser_CurrentToken
        END IF
        IF NOT __Parser_IsInputTargetNode(varNode) THEN
            __Parser_ReportError "Expected variable", varStartToken
        END IF

        DIM varType AS LONG: varType = Parser_GetNodeType(varNode)
        IF varType = SYMBOLS_TYPE_UNKNOWN _ORELSE varType = SYMBOLS_TYPE_MEM _ORELSE varType = SYMBOLS_TYPE_UDT THEN
            __Parser_ReportError "INPUT only supports primitive variables", varStartToken
        END IF
        IF Symbols_IsBitType(varType) THEN
            __Parser_ReportError "INPUT cannot handle _BIT variables", varStartToken
        END IF

        Parser_AddChild inputNode, varNode
        varCount = varCount + 1

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSE
            EXIT DO
        END IF
    LOOP

    IF varCount = 0 THEN
        __Parser_ReportError "Expected variable", __Parser_CurrentToken
    END IF

    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseInputStatement = inputNode
END FUNCTION

FUNCTION __Parser_ParseBuiltinCallStatement& (callName AS STRING, allowTypeOverride AS _BYTE)
    DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
    DIM dummyRes AS _BYTE
    DIM callTokenIdx AS LONG: callTokenIdx = __Parser_CurrentToken
    DIM callNode AS LONG: callNode = Parser_NewNode(PARSER_NODE_TYPE_CALL, callName, t.fileName, t.lineNumber)

    __Parser_CurrentToken = __Parser_CurrentToken + 1

    WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
        IF allowTypeOverride _ANDALSO __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "AS" THEN
            WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            WEND
            EXIT WHILE
        END IF

        DIM startArgT AS LONG: startArgT = __Parser_CurrentToken
        DIM argNode AS LONG: argNode = __Parser_ParseExpression
        IF argNode <> 0 THEN Parser_AddChild callNode, argNode

        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        ELSEIF __Parser_CurrentToken = startArgT THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
    WEND

    __Parser_ValidateBitRestrictedCall callNode, callTokenIdx
    dummyRes = __Parser_ConsumeStatementTerminator
    __Parser_ParseBuiltinCallStatement = callNode
END FUNCTION

FUNCTION __Parser_ParseStatement&
    DIM dummyRes AS _BYTE

    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ":" THEN
        __Parser_CurrentToken = __Parser_CurrentToken + 1
        __Parser_ParseStatement = 0
        EXIT FUNCTION
    END IF

    IF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) THEN
        IF __Parser_IsNumericLabelText(Lexer_Tokens(__Parser_CurrentToken).value) THEN
            __Parser_ParseStatement = __Parser_ParseLineNumberLabelStatement
            EXIT FUNCTION
        END IF
    END IF

    IF __Parser_IsLabelToken(__Parser_CurrentToken) THEN
        IF __Parser_CurrentToken + 1 <= Lexer_TokenCount THEN
            IF Lexer_Tokens(__Parser_CurrentToken + 1).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__Parser_CurrentToken + 1).value = _CHR_COLON THEN
                __Parser_ParseStatement = __Parser_ParseLabelStatement
                EXIT FUNCTION
            END IF
        END IF
    END IF
    
    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
        DIM t AS Lexer_Token: t = Lexer_Tokens(__Parser_CurrentToken)
        DIM k AS STRING: k = UCASE$(t.value)
        IF k = "ON" THEN
            IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO Lexer_Tokens(__Parser_CurrentToken + 1).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = "ERROR" THEN
                __Parser_ParseStatement = __Parser_ParseOnErrorStatement
                EXIT FUNCTION
            END IF
        END IF
        IF k = "PRINT" THEN
            __Parser_ParseStatement = __Parser_ParsePrintStatement
            EXIT FUNCTION
        ELSEIF k = "WRITE" THEN
            __Parser_ParseStatement = __Parser_ParseWriteStatement
            EXIT FUNCTION
        ELSEIF k = "OPEN" THEN
            __Parser_ParseStatement = __Parser_ParseOpenStatement
            EXIT FUNCTION
        ELSEIF k = "CLOSE" THEN
            __Parser_ParseStatement = __Parser_ParseCloseStatement
            EXIT FUNCTION
        ELSEIF k = "GET" THEN
            __Parser_ParseStatement = __Parser_ParseGetStatement
            EXIT FUNCTION
        ELSEIF k = "LINE" THEN
            IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO Lexer_Tokens(__Parser_CurrentToken + 1).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = "INPUT" THEN
                __Parser_ParseStatement = __Parser_ParseLineInputStatement
            ELSE
                __Parser_ParseStatement = __Parser_ParseLineStatement
            END IF
            EXIT FUNCTION
        ELSEIF k = "PSET" THEN
            __Parser_ParseStatement = __Parser_ParsePsetPresetStatement(CALLNAME_GRAPHICS_PSET)
            EXIT FUNCTION
        ELSEIF k = "PRESET" THEN
            __Parser_ParseStatement = __Parser_ParsePsetPresetStatement(CALLNAME_GRAPHICS_PRESET)
            EXIT FUNCTION
        ELSEIF k = "DRAW" THEN
            __Parser_ParseStatement = __Parser_ParseDrawStatement
            EXIT FUNCTION
        ELSEIF k = "CIRCLE" THEN
            __Parser_ParseStatement = __Parser_ParseCircleStatement
            EXIT FUNCTION
        ELSEIF k = "DECLARE" THEN
            __Parser_ParseStatement = __Parser_ParseDeclareStatement
            EXIT FUNCTION
        ELSEIF k = "INPUT" THEN
            __Parser_ParseStatement = __Parser_ParseInputStatement
            EXIT FUNCTION
        ELSEIF k = "OUT" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_BLEND" _ORELSE k = "_DONTBLEND" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "GOTO" THEN
            __Parser_ParseStatement = __Parser_ParseJumpStatement(PARSER_NODE_TYPE_GOTO)
            EXIT FUNCTION
        ELSEIF k = "GOSUB" THEN
            __Parser_ParseStatement = __Parser_ParseJumpStatement(PARSER_NODE_TYPE_GOSUB)
            EXIT FUNCTION
        ELSEIF k = "RETURN" THEN
            __Parser_ParseStatement = __Parser_ParseReturnStatement
            EXIT FUNCTION
        ELSEIF k = "RESUME" THEN
            __Parser_ParseStatement = __Parser_ParseResumeStatement
            EXIT FUNCTION
        ELSEIF k = "PALETTE" THEN
            IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO Lexer_Tokens(__Parser_CurrentToken + 1).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = "USING" THEN
                __Parser_ParseStatement = __Parser_ParsePaletteUsingStatement
            ELSE
                __Parser_ParseStatement = __Parser_ParsePaletteStatement
            END IF
            EXIT FUNCTION
        ELSEIF k = "_LIMIT" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_DELAY" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_MEMFREE" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_MEMPUT" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _TRUE)
            EXIT FUNCTION
        ELSEIF k = "_MEMGET" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "CLS" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "SCREEN" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "COLOR" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "LOCATE" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_DISPLAY" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "_DEST" _ORELSE k = "_SOURCE" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "CHDIR" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "KILL" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "SWAP" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _TRUE)
            EXIT FUNCTION
        ELSEIF k = "PUT" THEN
            __Parser_ParseStatement = __Parser_ParseBuiltinCallStatement(t.value, _TRUE)
            EXIT FUNCTION
        ELSEIF k = "CONST" THEN
            DIM lineStartToken AS LONG: lineStartToken = __Parser_CurrentToken
            DIM lineEndToken AS LONG: lineEndToken = __Parser_CurrentToken
            WHILE lineEndToken <= Lexer_TokenCount
                IF __Parser_IsStatementTerminator(lineEndToken) THEN EXIT WHILE
                lineEndToken = lineEndToken + 1
            WEND

            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DO
                IF NOT __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                    IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO LEFT$(Lexer_Tokens(__Parser_CurrentToken).value, 1) = "_") THEN
                        ConstEval_ReportError "Expected CONST name = value/expression", t.lineNumber, ConstEval_FormatLine(lineStartToken, lineEndToken)
                    END IF
                END IF

                DIM constNameToken AS LONG: constNameToken = __Parser_CurrentToken
                DIM constName AS STRING: constName = __Parser_ReadDottedName(_TRUE, _TRUE)
                __Parser_ValidateIdentifierName constName, Lexer_Tokens(constNameToken).fileName, constNameToken, "Invalid name"

                IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "=") THEN
                    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." THEN
                        __Parser_ReportError "Expected =", __Parser_CurrentToken
                    ELSE
                        ConstEval_ReportError "Expected =", t.lineNumber, ConstEval_FormatLine(lineStartToken, lineEndToken)
                    END IF
                END IF
                __Parser_CurrentToken = __Parser_CurrentToken + 1

                DIM constValue AS ConstEval_Value
                DIM nextConstToken AS LONG
                IF NOT ConstEval_Evaluate(__Parser_CurrentToken, lineEndToken, __Parser_CurrentProcedure, constValue, nextConstToken) THEN
                    DIM formattedLine AS STRING: formattedLine = ConstEval_FormatLine(lineStartToken, lineEndToken)
                    IF __ConstEval_ErrorMessage = "Cannot use _OFFSET symbols after numbers" THEN formattedLine = ""
                    ConstEval_ReportError __ConstEval_ErrorMessage, t.lineNumber, formattedLine
                END IF

                __Parser_CurrentToken = nextConstToken
                IF __Parser_CurrentToken < lineEndToken THEN
                    IF Lexer_Tokens(__Parser_CurrentToken).tokenType <> LEXER_TOKEN_TYPE_SYMBOL _ORELSE Lexer_Tokens(__Parser_CurrentToken).value <> "," THEN
                        ConstEval_ReportError "Unexpected element '" + ConstEval_FormatLine(__Parser_CurrentToken, __Parser_CurrentToken + 1) + "'", t.lineNumber, ConstEval_FormatLine(lineStartToken, lineEndToken)
                    END IF
                END IF

                DIM explicitType AS LONG: explicitType = Symbols_GetTypeFromSuffix(constName, SYMBOLS_TYPE_UNKNOWN)
                IF explicitType <> SYMBOLS_TYPE_UNKNOWN THEN
                    DIM castValue AS ConstEval_Value
                    IF explicitType = SYMBOLS_TYPE_STRING THEN
                        IF constValue.dataType <> SYMBOLS_TYPE_STRING THEN
                            ConstEval_ReportError "Type mismatch", t.lineNumber, ConstEval_FormatLine(lineStartToken, lineEndToken)
                        END IF
                    ELSE
                        IF constValue.dataType = SYMBOLS_TYPE_STRING THEN
                            ConstEval_ReportError "Type mismatch", t.lineNumber, ConstEval_FormatLine(lineStartToken, lineEndToken)
                        END IF
                        __ConstEval_CastValue constValue, explicitType, castValue
                        constValue = castValue
                    END IF
                END IF

                DIM storedConstName AS STRING
                IF LEN(__Parser_CurrentProcedure) > 0 THEN
                    storedConstName = Symbols_MakeScopedConstName(__Parser_CurrentProcedure, constName)
                ELSE
                    storedConstName = __Symbols_EncodeDots(__Symbols_StripSuffix(constName))
                END IF
                DIM symIdxC AS LONG: symIdxC = Symbols_Add(storedConstName, constValue.dataType, _TRUE, LEN(__Parser_CurrentProcedure) = 0)
                Symbols_Symbols(symIdxC).dataType = constValue.dataType
                Symbols_Symbols(symIdxC).isConstant = _TRUE
                Symbols_Symbols(symIdxC).udtName = ""
                Symbols_Symbols(symIdxC).constStringValue = constValue.stringValue
                Symbols_Symbols(symIdxC).constIntValue = constValue.intValue
                Symbols_Symbols(symIdxC).constUIntValue = constValue.uintValue
                Symbols_Symbols(symIdxC).constFloatValue = constValue.floatValue

                IF __Parser_CurrentToken < lineEndToken _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSE
                    EXIT DO
                END IF
            LOOP

            dummyRes = __Parser_ConsumeStatementTerminator
            __Parser_ParseStatement = 0
            EXIT FUNCTION
        ELSEIF k = "_DEFINE" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM defineRangesStart AS LONG: defineRangesStart = __Parser_CurrentToken
            DIM defineAsToken AS LONG: defineAsToken = __Parser_CurrentToken
            WHILE defineAsToken <= Lexer_TokenCount
                IF Lexer_Tokens(defineAsToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(defineAsToken).value) = "AS" THEN EXIT WHILE
                IF Lexer_Tokens(defineAsToken).tokenType = LEXER_TOKEN_TYPE_EOL THEN EXIT WHILE
                defineAsToken = defineAsToken + 1
            WEND

            IF defineAsToken > Lexer_TokenCount _ORELSE NOT (Lexer_Tokens(defineAsToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(defineAsToken).value) = "AS") THEN
                __Parser_ReportError "Expected AS", defineRangesStart
            END IF

            __Parser_CurrentToken = defineAsToken + 1
            DIM defineType AS LONG: defineType = __Parser_ParseBareType
            IF defineType = SYMBOLS_TYPE_UNKNOWN THEN
                __Parser_ReportError "Expected type after AS", __Parser_CurrentToken
            END IF

            __Parser_CurrentToken = defineRangesStart
            __Parser_ParseTypeRuleStatement defineType
            IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "AS") THEN
                __Parser_ReportError "Expected AS", __Parser_CurrentToken
            END IF
            __Parser_CurrentToken = defineAsToken
            WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO Lexer_Tokens(__Parser_CurrentToken).tokenType <> LEXER_TOKEN_TYPE_EOL
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            WEND
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            __Parser_ParseStatement = 0
            EXIT FUNCTION
        ELSEIF k = "DEFINT" _ORELSE k = "DEFSNG" _ORELSE k = "DEFLNG" _ORELSE k = "DEFDBL" _ORELSE k = "DEFSTR" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            SELECT CASE k
                CASE "DEFINT"
                    __Parser_ParseTypeRuleStatement SYMBOLS_TYPE_INTEGER
                CASE "DEFSNG"
                    __Parser_ParseTypeRuleStatement SYMBOLS_TYPE_SINGLE
                CASE "DEFLNG"
                    __Parser_ParseTypeRuleStatement SYMBOLS_TYPE_LONG
                CASE "DEFDBL"
                    __Parser_ParseTypeRuleStatement SYMBOLS_TYPE_DOUBLE
                CASE ELSE
                    __Parser_ParseTypeRuleStatement SYMBOLS_TYPE_STRING
            END SELECT
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            __Parser_ParseStatement = 0
            EXIT FUNCTION
        ELSEIF k = "OPTION" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                DIM optionKeyword AS STRING: optionKeyword = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
                IF optionKeyword = "BASE" THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    IF __Parser_Match(LEXER_TOKEN_TYPE_NUMBER_LITERAL) THEN
                        __Parser_ArrayBase = VAL(Lexer_Tokens(__Parser_CurrentToken).value)
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    END IF
                ELSEIF optionKeyword = "_EXPLICIT" THEN
                    __Parser_OptionExplicit = _TRUE
                    __Parser_OptionExplicitArray = _TRUE
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSEIF optionKeyword = "_EXPLICITARRAY" THEN
                    __Parser_OptionExplicitArray = _TRUE
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                ELSE
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                END IF
            END IF
            WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO Lexer_Tokens(__Parser_CurrentToken).tokenType <> LEXER_TOKEN_TYPE_EOL
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            WEND
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            __Parser_ParseStatement = 0
            EXIT FUNCTION
        ELSEIF k = "TYPE" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                DIM udtToken AS LONG: udtToken = __Parser_CurrentToken
                DIM udtName AS STRING: udtName = Lexer_Tokens(udtToken).value
                __Parser_ValidateIdentifierName udtName, Lexer_Tokens(udtToken).fileName, udtToken, "Invalid name"
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." THEN
                    __Parser_ReportErrorWithFormat "Expected TYPE typename", __Parser_CurrentToken, _FALSE, _TRUE
                END IF
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                
                DIM udtIdx AS LONG: udtIdx = Symbols_AddUDT(udtName)
                DIM typeNode AS LONG: typeNode = Parser_NewNode(PARSER_NODE_TYPE_TYPE_DEF, udtName, t.fileName, t.lineNumber)
                
                WHILE __Parser_CurrentToken <= Lexer_TokenCount
                    IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "END" THEN
                        IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = "TYPE" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 2
                            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                            EXIT WHILE
                        END IF
                    END IF
                    
                    IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                        DIM memberToken AS LONG: memberToken = __Parser_CurrentToken
                        DIM mName AS STRING: mName = Lexer_Tokens(memberToken).value
                        __Parser_ValidateIdentifierName mName, Lexer_Tokens(memberToken).fileName, memberToken, "Invalid name"
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                        DIM mNode AS LONG: mNode = Parser_NewNode(PARSER_NODE_TYPE_IDENTIFIER, mName, t.fileName, t.lineNumber)
                        DIM memberHadParens AS _BYTE
                        __Parser_ParseRangesInto mNode, t.fileName, t.lineNumber, memberHadParens
                        IF memberHadParens _ANDALSO Parser_Nodes(mNode).firstChild = 0 THEN
                            __Parser_ReportError "Expected array bounds in TYPE member declaration", memberToken
                        END IF
                        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." THEN
                            __Parser_ReportErrorWithFormat "Expected element-name AS type, AS type element-list, or END TYPE", __Parser_CurrentToken, _FALSE, _TRUE
                        END IF
                        DIM mType AS _BYTE: mType = __Parser_ParseType
                        DIM mUDTName AS STRING: mUDTName = __Parser_LastUDTName
                        DIM mFixedStringLength AS LONG: mFixedStringLength = __Parser_LastFixedStringLength
                        IF mType = SYMBOLS_TYPE_UNKNOWN THEN mType = __Parser_GetNameTypeFromSuffix(mName)
                        IF LEN(mUDTName) = 0 THEN mUDTName = Symbols_GetBuiltinUDTName(mType)
                        IF Symbols_IsBitType(mType) THEN
                            DIM bitTypeToken AS LONG: bitTypeToken = __Parser_LastTypeStartToken
                            IF bitTypeToken = 0 THEN bitTypeToken = __Parser_CurrentToken - 1
                            __Parser_ReportError "Cannot use _BIT inside user defined types", bitTypeToken
                        END IF

                        DIM mRangeCount AS LONG: mRangeCount = 0
                        DIM walkRangeNode AS LONG: walkRangeNode = Parser_Nodes(mNode).firstChild
                        WHILE walkRangeNode <> 0
                            mRangeCount = mRangeCount + 1
                            walkRangeNode = Parser_Nodes(walkRangeNode).nextSibling
                        WEND

                        Symbols_AddUDTMember udtIdx, mName, mType, mUDTName, (Parser_Nodes(mNode).firstChild <> 0), mRangeCount, Parser_Nodes(mNode).firstChild, mFixedStringLength
                        Parser_AddChild typeNode, mNode
                    ELSEIF NOT __Parser_Match(LEXER_TOKEN_TYPE_EOL) THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    END IF
                    dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                WEND
                __Parser_ParseStatement = typeNode
                EXIT FUNCTION
            END IF
        ELSEIF k = "FUNCTION" _ORELSE k = "SUB" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM isFunc AS _BYTE: isFunc = (k = "FUNCTION")
            IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                DIM procToken AS LONG: procToken = __Parser_CurrentToken
                DIM procName AS STRING: procName = __Parser_ReadDottedName(_FALSE, _FALSE)
                __Parser_ValidateIdentifierName procName, Lexer_Tokens(procToken).fileName, procToken, "Invalid name"
                DIM procType AS LONG: procType = _IIF(isFunc, __Parser_GetNameTypeFromSuffix(procName), SYMBOLS_TYPE_UNKNOWN)
                IF isFunc THEN
                    DIM symIdxProc AS LONG: symIdxProc = Symbols_Add(procName, procType, _FALSE, _TRUE)
                    Symbols_Symbols(symIdxProc).bindPlainName = _TRUE
                    Symbols_Symbols(symIdxProc).isProcedure = _TRUE
                END IF
                
                DIM procNode AS LONG: procNode = Parser_NewNode(_IIF(isFunc, PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB), procName, t.fileName, t.lineNumber)
                DIM prevProcedure AS STRING: prevProcedure = __Parser_CurrentProcedure
                DIM prevProcedureNodeType AS LONG: prevProcedureNodeType = __Parser_CurrentProcedureNodeType
                __Parser_CurrentProcedure = __Symbols_StripSuffix(procName)
                __Parser_CurrentProcedureNodeType = Parser_Nodes(procNode).nodeType
                IF isFunc THEN
                    DIM funcResultName AS STRING: funcResultName = Symbols_MakeScopedLocalName(__Parser_CurrentProcedure, procName)
                    DIM symIdxResult AS LONG: symIdxResult = Symbols_Add(funcResultName, procType, _FALSE, _FALSE)
                    Symbols_Symbols(symIdxResult).bindPlainName = _TRUE
                    Symbols_Symbols(symIdxResult).udtName = Symbols_GetBuiltinUDTName(procType)
                END IF
                
                ' Parameters
                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    WHILE __Parser_CurrentToken <= Lexer_TokenCount
                        IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                            EXIT WHILE
                        END IF
                        
                        IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                            DIM paramToken AS LONG: paramToken = __Parser_CurrentToken
                            DIM pName AS STRING: pName = __Parser_ReadDottedName(_FALSE, _FALSE)
                            __Parser_ValidateIdentifierName pName, Lexer_Tokens(paramToken).fileName, paramToken, "Invalid name"
                            DIM isArrayParam AS _BYTE: isArrayParam = _FALSE
                            IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "(" THEN
                                __Parser_CurrentToken = __Parser_CurrentToken + 1
                                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = ")" THEN
                                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                                    isArrayParam = _TRUE
                                END IF
                            END IF
                            DIM pType AS _BYTE: pType = __Parser_ParseType
                            DIM pUDTName AS STRING: pUDTName = __Parser_LastUDTName
                            DIM pFixedStringLength AS LONG: pFixedStringLength = __Parser_LastFixedStringLength
                            DIM pBitLength AS LONG: pBitLength = __Parser_LastBitLength
                            IF pType = SYMBOLS_TYPE_UNKNOWN THEN pType = __Parser_GetNameTypeFromSuffix(pName)
                            IF LEN(pUDTName) = 0 THEN pUDTName = Symbols_GetBuiltinUDTName(pType)
                            IF Symbols_IsBitType(pType) THEN
                                IF pBitLength = 0 THEN pBitLength = 1
                                IF isArrayParam _ANDALSO pBitLength > 63 THEN
                                    __Parser_ReportError "Cannot create a _BIT array of size > 63 bits", __Parser_LastTypeStartToken
                                END IF
                            END IF

                            DIM storedParamName AS STRING: storedParamName = Symbols_MakeScopedLocalName(__Parser_CurrentProcedure, pName)
                             
                            DIM pNode AS LONG: pNode = Parser_NewNode(PARSER_NODE_TYPE_PARAM, storedParamName, t.fileName, t.lineNumber)
                            Parser_AddChild procNode, pNode
                            DIM symIdxP AS LONG: symIdxP = Symbols_Add(storedParamName, pType, _FALSE, _FALSE)
                            Symbols_Symbols(symIdxP).bindPlainName = _TRUE
                            Symbols_Symbols(symIdxP).udtName = pUDTName
                            Symbols_Symbols(symIdxP).isArray = isArrayParam
                            Symbols_Symbols(symIdxP).isArrayParameter = isArrayParam
                            Symbols_Symbols(symIdxP).arrayDimensions = _IIF(isArrayParam, 1, 0)
                            Symbols_Symbols(symIdxP).fixedStringLength = pFixedStringLength
                            Symbols_Symbols(symIdxP).bitLength = pBitLength
                        END IF
                        
                        IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                        ELSEIF Lexer_Tokens(__Parser_CurrentToken).tokenType <> LEXER_TOKEN_TYPE_SYMBOL THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1 ' Emergency advance
                        END IF
                    WEND
                END IF
                
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                
                ' Body
                DIM bodyBlock AS LONG: bodyBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "BODY", t.fileName, t.lineNumber)
                Parser_AddChild procNode, bodyBlock
                
                WHILE __Parser_CurrentToken <= Lexer_TokenCount
                    DIM tkB AS Lexer_Token: tkB = Lexer_Tokens(__Parser_CurrentToken)
                    IF tkB.tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                        DIM kB AS STRING: kB = UCASE$(tkB.value)
                        IF kB = "END" THEN
                            IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = k THEN
                                __Parser_CurrentToken = __Parser_CurrentToken + 2
                                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                                EXIT WHILE
                            END IF
                        END IF
                    END IF
                    
                    DIM startBT AS LONG: startBT = __Parser_CurrentToken
                    __Parser_ClearPendingImplicitDecls
                    DIM sB AS LONG: sB = __Parser_ParseStatement
                    sB = __Parser_WrapPendingImplicitDecls(sB, tkB.fileName, tkB.lineNumber)
                    IF sB <> 0 THEN Parser_AddChild bodyBlock, sB
                    IF __Parser_CurrentToken = startBT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                WEND
                __Parser_CurrentProcedure = prevProcedure
                __Parser_CurrentProcedureNodeType = prevProcedureNodeType
                
                __Parser_ParseStatement = procNode
                EXIT FUNCTION
            END IF
        ELSEIF k = "END" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM endStatementNode AS LONG: endStatementNode = Parser_NewNode(PARSER_NODE_TYPE_END, "", t.fileName, t.lineNumber)
            IF NOT __Parser_Match(LEXER_TOKEN_TYPE_EOL) THEN
                IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = _CHR_COLON) THEN
                    DIM endExitExprNode AS LONG: endExitExprNode = __Parser_ParseExpression
                    IF endExitExprNode = 0 THEN
                        __Parser_ReportError "Expected exit code expression", __Parser_CurrentToken
                    END IF
                    Parser_AddChild endStatementNode, endExitExprNode
                END IF
            END IF
            dummyRes = __Parser_ConsumeStatementTerminator
            __Parser_ParseStatement = endStatementNode
            EXIT FUNCTION
        ELSEIF k = "SYSTEM" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM systemStatementNode AS LONG: systemStatementNode = Parser_NewNode(PARSER_NODE_TYPE_SYSTEM, "", t.fileName, t.lineNumber)
            IF NOT __Parser_Match(LEXER_TOKEN_TYPE_EOL) THEN
                IF NOT (__Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = _CHR_COLON) THEN
                    DIM systemExitExprNode AS LONG: systemExitExprNode = __Parser_ParseExpression
                    IF systemExitExprNode = 0 THEN
                        __Parser_ReportError "Expected exit code expression", __Parser_CurrentToken
                    END IF
                    Parser_AddChild systemStatementNode, systemExitExprNode
                END IF
            END IF
            dummyRes = __Parser_ConsumeStatementTerminator
            __Parser_ParseStatement = systemStatementNode
            EXIT FUNCTION
        ELSEIF k = "EXIT" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF NOT __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                __Parser_ReportError "Expected SUB or FUNCTION", __Parser_CurrentToken
            END IF

            DIM exitKind AS STRING: exitKind = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
            IF exitKind <> "SUB" _ANDALSO exitKind <> "FUNCTION" _ANDALSO exitKind <> "DO" _ANDALSO exitKind <> "FOR" THEN
                __Parser_ReportError "Expected SUB, FUNCTION, DO, or FOR", __Parser_CurrentToken
            END IF
            IF (exitKind = "SUB" _ORELSE exitKind = "FUNCTION") _ANDALSO (LEN(__Parser_CurrentProcedure) = 0 _ORELSE __Parser_CurrentProcedureNodeType = 0) THEN
                __Parser_ReportError "EXIT " + exitKind + " can only be used inside a procedure", __Parser_CurrentToken
            END IF
            IF exitKind = "SUB" _ANDALSO __Parser_CurrentProcedureNodeType <> PARSER_NODE_TYPE_SUB THEN
                __Parser_ReportError "EXIT SUB can only be used inside SUB", __Parser_CurrentToken
            END IF
            IF exitKind = "FUNCTION" _ANDALSO __Parser_CurrentProcedureNodeType <> PARSER_NODE_TYPE_FUNCTION THEN
                __Parser_ReportError "EXIT FUNCTION can only be used inside FUNCTION", __Parser_CurrentToken
            END IF
            IF exitKind = "DO" _ANDALSO NOT __Parser_HasLoopContext("DO") THEN
                __Parser_ReportError "EXIT DO can only be used inside DO...LOOP", __Parser_CurrentToken
            END IF
            IF exitKind = "FOR" _ANDALSO NOT __Parser_HasLoopContext("FOR") THEN
                __Parser_ReportError "EXIT FOR can only be used inside FOR...NEXT", __Parser_CurrentToken
            END IF

            __Parser_CurrentToken = __Parser_CurrentToken + 1
            dummyRes = __Parser_ConsumeStatementTerminator
            __Parser_ParseStatement = Parser_NewNode(PARSER_NODE_TYPE_EXIT, exitKind, t.fileName, t.lineNumber)
            EXIT FUNCTION
        ELSEIF k = "IF" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            __Parser_ParseStatement = __Parser_ParseIfStmt(t.fileName, t.lineNumber)
            EXIT FUNCTION
        ELSEIF k = "WHILE" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM whileNode AS LONG: whileNode = Parser_NewNode(PARSER_NODE_TYPE_WHILE, "", t.fileName, t.lineNumber)
            DIM whileCond AS LONG: whileCond = __Parser_ParseExpression
            Parser_AddChild whileNode, whileCond
            
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            
            DIM whileBlock AS LONG: whileBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "WHILE", t.fileName, t.lineNumber)
            Parser_AddChild whileNode, whileBlock
            
            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "WEND" THEN EXIT WHILE
                DIM startWT AS LONG: startWT = __Parser_CurrentToken
                __Parser_PushPendingImplicitDecls
                __Parser_ClearPendingImplicitDecls
                DIM sW AS LONG: sW = __Parser_ParseStatement
                sW = __Parser_WrapPendingImplicitDecls(sW, Lexer_Tokens(startWT).fileName, Lexer_Tokens(startWT).lineNumber)
                __Parser_PopPendingImplicitDecls
                IF sW <> 0 THEN Parser_AddChild whileBlock, sW
                IF __Parser_CurrentToken = startWT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
            WEND
            
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "WEND" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            END IF
            __Parser_ParseStatement = whileNode
            EXIT FUNCTION
        ELSEIF k = "DO" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM doNode AS LONG: doNode = Parser_NewNode(PARSER_NODE_TYPE_DO, "", t.fileName, t.lineNumber)
            
            DIM condType AS STRING
            DIM doCond AS LONG
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                DIM doK AS STRING: doK = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
                IF doK = "WHILE" _ORELSE doK = "UNTIL" THEN
                    condType = doK
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    doCond = __Parser_ParseExpression
                END IF
            END IF
            Parser_Nodes(doNode).value = "PRE_" + condType
            IF doCond <> 0 THEN Parser_AddChild doNode, doCond
            
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            
            DIM doBlock AS LONG: doBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "DO", t.fileName, t.lineNumber)
            Parser_AddChild doNode, doBlock
            __Parser_PushLoopContext "DO"
            
            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "LOOP" THEN EXIT WHILE
                DIM startDT AS LONG: startDT = __Parser_CurrentToken
                __Parser_PushPendingImplicitDecls
                __Parser_ClearPendingImplicitDecls
                DIM sD AS LONG: sD = __Parser_ParseStatement
                sD = __Parser_WrapPendingImplicitDecls(sD, Lexer_Tokens(startDT).fileName, Lexer_Tokens(startDT).lineNumber)
                __Parser_PopPendingImplicitDecls
                IF sD <> 0 THEN Parser_AddChild doBlock, sD
                IF __Parser_CurrentToken = startDT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
            WEND
            __Parser_PopLoopContext
            
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "LOOP" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
                IF LEN(condType) = 0 THEN
                    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) THEN
                        DIM lk AS STRING: lk = UCASE$(Lexer_Tokens(__Parser_CurrentToken).value)
                        IF lk = "WHILE" _ORELSE lk = "UNTIL" THEN
                            Parser_Nodes(doNode).value = "POST_" + lk
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                            DIM loopCond AS LONG: loopCond = __Parser_ParseExpression
                            Parser_AddChild doNode, loopCond
                        END IF
                    END IF
                END IF
                dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            END IF
            __Parser_ParseStatement = doNode
            EXIT FUNCTION
        ELSEIF k = "SELECT" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "CASE" THEN
                __Parser_CurrentToken = __Parser_CurrentToken + 1
            END IF
            
            DIM selectNode AS LONG: selectNode = Parser_NewNode(PARSER_NODE_TYPE_SELECT, "", t.fileName, t.lineNumber)
            DIM selExpr AS LONG: selExpr = __Parser_ParseExpression
            Parser_AddChild selectNode, selExpr
            
            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
            
            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                DIM tkS AS Lexer_Token: tkS = Lexer_Tokens(__Parser_CurrentToken)
                IF tkS.tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                    DIM kS AS STRING: kS = UCASE$(tkS.value)
                    IF kS = "END" THEN
                        IF __Parser_CurrentToken + 1 <= Lexer_TokenCount _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken + 1).value) = "SELECT" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 2
                            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                            EXIT WHILE
                        END IF
                    ELSEIF kS = "CASE" THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                        DIM caseNode AS LONG: caseNode = Parser_NewNode(PARSER_NODE_TYPE_CASE, "", tkS.fileName, tkS.lineNumber)
                        Parser_AddChild selectNode, caseNode
                        
                        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "ELSE" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                            Parser_Nodes(caseNode).value = "ELSE"
                        ELSE
                            ' Parse case conditions
                            WHILE __Parser_CurrentToken <= Lexer_TokenCount
                                IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "IS" THEN
                                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                                    DIM isOp AS STRING: isOp = ""
                                    IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) THEN
                                        isOp = Lexer_Tokens(__Parser_CurrentToken).value
                                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                                    END IF
                                    DIM isNode AS LONG: isNode = Parser_NewNode(PARSER_NODE_TYPE_CASE_IS, isOp, tkS.fileName, tkS.lineNumber)
                                    DIM isExpr AS LONG: isExpr = __Parser_ParseExpression
                                    Parser_AddChild isNode, isExpr
                                    Parser_AddChild caseNode, isNode
                                ELSE
                                    DIM expr1S AS LONG: expr1S = __Parser_ParseExpression
                                    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "TO" THEN
                                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                                        DIM expr2S AS LONG: expr2S = __Parser_ParseExpression
                                        DIM rangeNodeS AS LONG: rangeNodeS = Parser_NewNode(PARSER_NODE_TYPE_RANGE, "", tkS.fileName, tkS.lineNumber)
                                        Parser_AddChild rangeNodeS, expr1S
                                        Parser_AddChild rangeNodeS, expr2S
                                        Parser_AddChild caseNode, rangeNodeS
                                    ELSE
                                        Parser_AddChild caseNode, expr1S
                                    END IF
                                END IF
                                
                                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                                ELSE
                                    EXIT WHILE
                                END IF
                            WEND
                        END IF
                        dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                        
                        DIM caseBlock AS LONG: caseBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "CASE", tkS.fileName, tkS.lineNumber)
                        Parser_AddChild caseNode, caseBlock
                        
                        WHILE __Parser_CurrentToken <= Lexer_TokenCount
                            DIM tkC AS Lexer_Token: tkC = Lexer_Tokens(__Parser_CurrentToken)
                            IF tkC.tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
                                DIM kC AS STRING: kC = UCASE$(tkC.value)
                                IF kC = "CASE" _ORELSE kC = "END" THEN EXIT WHILE
                            END IF
                            DIM startCB AS LONG: startCB = __Parser_CurrentToken
                            __Parser_PushPendingImplicitDecls
                            __Parser_ClearPendingImplicitDecls
                            DIM sC AS LONG: sC = __Parser_ParseStatement
                            sC = __Parser_WrapPendingImplicitDecls(sC, Lexer_Tokens(startCB).fileName, Lexer_Tokens(startCB).lineNumber)
                            __Parser_PopPendingImplicitDecls
                            IF sC <> 0 THEN Parser_AddChild caseBlock, sC
                            IF __Parser_CurrentToken = startCB THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                        WEND
                    ELSE
                        ' Unexpected keyword in SELECT block, skip or break
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    END IF
                ELSE
                    ' Skip unexpected tokens in SELECT block
                    IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_EOL THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    ELSE
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    END IF
                END IF
            WEND
            
            __Parser_ParseStatement = selectNode
            EXIT FUNCTION
        ELSEIF k = "FOR" THEN
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM forNode AS LONG: forNode = Parser_NewNode(PARSER_NODE_TYPE_FOR, "", t.fileName, t.lineNumber)
            
            IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                DIM loopVarToken AS LONG: loopVarToken = __Parser_CurrentToken
                DIM loopVar AS STRING: loopVar = __Parser_ReadDottedName(_TRUE, _FALSE)
                DIM resolvedLoopVar AS STRING: resolvedLoopVar = __Parser_ResolveIdentifierName(loopVar)
                DIM storedLoopVar AS STRING: storedLoopVar = resolvedLoopVar
                DIM loopSymIdx AS LONG: loopSymIdx = Symbols_GetIdx(storedLoopVar)
                IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "." THEN
                    __Parser_ReportError "Expected =", __Parser_CurrentToken
                END IF
                IF loopSymIdx = 0 THEN
                    __Parser_ValidateIdentifierName loopVar, Lexer_Tokens(loopVarToken).fileName, loopVarToken, "Invalid variable name"
                    IF __Parser_OptionExplicit THEN
                        __Parser_ReportError "Variable '" + loopVar + "' (" + __Parser_GetTypeDisplayName(__Parser_GetNameTypeFromSuffix(loopVar)) + ") not defined", loopVarToken
                    END IF
                    DIM loopVarType AS LONG: loopVarType = __Parser_GetNameTypeFromSuffix(loopVar)
                    storedLoopVar = __Parser_GetTypedStoredName(loopVar, loopVarType, __Parser_UseScopedLocalStorage(_FALSE))
                    loopSymIdx = Symbols_Add(storedLoopVar, loopVarType, _FALSE, LEN(__Parser_CurrentProcedure) = 0)
                    Symbols_Symbols(loopSymIdx).bindPlainName = _FALSE
                    Symbols_Symbols(loopSymIdx).udtName = Symbols_GetBuiltinUDTName(loopVarType)
                    IF Symbols_IsBitType(loopVarType) THEN Symbols_Symbols(loopSymIdx).bitLength = 1
                    __Parser_RecordImplicitScalarDecl storedLoopVar, t.fileName, t.lineNumber
                END IF
                Parser_Nodes(forNode).value = storedLoopVar
                
                IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "=" THEN
                    __Parser_CurrentToken = __Parser_CurrentToken + 1
                    DIM startExpr AS LONG: startExpr = __Parser_ParseExpression
                    Parser_AddChild forNode, startExpr
                    
                    IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "TO" THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                        DIM endExpr AS LONG: endExpr = __Parser_ParseExpression
                        Parser_AddChild forNode, endExpr
                        
                        dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                        
                        DIM forBlock AS LONG: forBlock = Parser_NewNode(PARSER_NODE_TYPE_BLOCK, "FOR", t.fileName, t.lineNumber)
                        Parser_AddChild forNode, forBlock
                        __Parser_PushLoopContext "FOR"
                        
                        WHILE __Parser_CurrentToken <= Lexer_TokenCount
                            IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "NEXT" THEN EXIT WHILE
                            DIM startFORT AS LONG: startFORT = __Parser_CurrentToken
                            __Parser_PushPendingImplicitDecls
                            __Parser_ClearPendingImplicitDecls
                            DIM s4 AS LONG: s4 = __Parser_ParseStatement
                            s4 = __Parser_WrapPendingImplicitDecls(s4, Lexer_Tokens(startFORT).fileName, Lexer_Tokens(startFORT).lineNumber)
                            __Parser_PopPendingImplicitDecls
                            IF s4 <> 0 THEN Parser_AddChild forBlock, s4
                            IF __Parser_CurrentToken = startFORT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                        WEND
                        __Parser_PopLoopContext
                        
                        IF __Parser_Match(LEXER_TOKEN_TYPE_KEYWORD) _ANDALSO UCASE$(Lexer_Tokens(__Parser_CurrentToken).value) = "NEXT" THEN
                            __Parser_CurrentToken = __Parser_CurrentToken + 1
                            ' Optional variable
                            IF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
                                __Parser_CurrentToken = __Parser_CurrentToken + 1
                            END IF
                            dummyRes = __Parser_Consume(LEXER_TOKEN_TYPE_EOL)
                        END IF
                        
                        __Parser_ParseStatement = forNode
                        EXIT FUNCTION
                    END IF
                END IF
            END IF
        ELSEIF k = "DIM" THEN
            __Parser_ParseStatement = __Parser_ParseDimStatement(t.fileName, t.lineNumber, _FALSE, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "STATIC" THEN
            __Parser_ParseStatement = __Parser_ParseDimStatement(t.fileName, t.lineNumber, _FALSE, _TRUE)
            EXIT FUNCTION
        ELSEIF k = "REDIM" THEN
            __Parser_ParseStatement = __Parser_ParseDimStatement(t.fileName, t.lineNumber, _TRUE, _FALSE)
            EXIT FUNCTION
        ELSEIF k = "DATA" THEN
            __Parser_ParseStatement = __Parser_ParseDataStatement
            EXIT FUNCTION
        ELSEIF k = "READ" THEN
            __Parser_ParseStatement = __Parser_ParseReadStatement
            EXIT FUNCTION
        ELSEIF k = "RESTORE" THEN
            __Parser_ParseStatement = __Parser_ParseRestoreStatement
            EXIT FUNCTION
        ELSE
            __Parser_ReportError "Unknown keyword in statement context: " + k, __Parser_CurrentToken
        END IF
    ELSEIF __Parser_Match(LEXER_TOKEN_TYPE_IDENTIFIER) THEN
        ' Assignment?
        DIM ti AS Lexer_Token: ti = Lexer_Tokens(__Parser_CurrentToken)
        
        ' NEW: Peek forward to see if this is an assignment to an identifier or member access
        ' We use __Parser_ParsePrimary which already handles complex member access like o.b.a
        DIM startPeekT AS LONG: startPeekT = __Parser_CurrentToken
        DIM targetNode AS LONG: targetNode = __Parser_ParsePrimary
        
        IF __Parser_Match(LEXER_TOKEN_TYPE_OPERATOR) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "=" THEN
            IF Parser_Nodes(targetNode).nodeType = PARSER_NODE_TYPE_IDENTIFIER THEN
                DIM targetName AS STRING: targetName = Parser_Nodes(targetNode).value
                DIM targetSymIdx AS LONG: targetSymIdx = Symbols_GetIdx(targetName)
                IF targetSymIdx = 0 THEN
                    DIM targetRawName AS STRING: targetRawName = Parser_Nodes(targetNode).rawValue
                    IF LEN(targetRawName) = 0 THEN targetRawName = targetName
                    IF __Parser_OptionExplicit THEN
                        __Parser_ReportError "Variable '" + targetRawName + "' (" + __Parser_GetTypeDisplayName(__Parser_GetNameTypeFromSuffix(targetRawName)) + ") not defined", startPeekT
                    END IF
                    DIM targetType AS LONG: targetType = __Parser_GetNameTypeFromSuffix(targetRawName)
                    targetName = __Parser_GetTypedStoredName(targetRawName, targetType, __Parser_UseScopedLocalStorage(_FALSE))
                    Parser_Nodes(targetNode).value = targetName
                    targetSymIdx = Symbols_Add(targetName, targetType, _FALSE, LEN(__Parser_CurrentProcedure) = 0)
                    Symbols_Symbols(targetSymIdx).bindPlainName = _FALSE
                    Symbols_Symbols(targetSymIdx).udtName = Symbols_GetBuiltinUDTName(targetType)
                    IF Symbols_IsBitType(targetType) THEN Symbols_Symbols(targetSymIdx).bitLength = 1
                    __Parser_RecordImplicitScalarDecl targetName, ti.fileName, ti.lineNumber
                END IF
            END IF
            __Parser_CurrentToken = __Parser_CurrentToken + 1
            DIM assignNode AS LONG: assignNode = Parser_NewNode(PARSER_NODE_TYPE_ASSIGN, _TRIM$(STR$(targetNode)), ti.fileName, ti.lineNumber)
            DIM valExpr AS LONG: valExpr = __Parser_ParseExpression
            IF valExpr <> 0 THEN
                Parser_AddChild assignNode, valExpr
            END IF
            
            dummyRes = __Parser_ConsumeStatementTerminator
            __Parser_ParseStatement = assignNode
            EXIT FUNCTION
        ELSE
            ' Not an assignment. Was it a sub call?
            ' Rollback if needed (but __Parser_ParsePrimary already consumed tokens)
            ' Actually, if it's not an assignment, it might be a sub call.
            ' Sub call identifiers don't have member access usually, but let's check.
            IF Parser_Nodes(targetNode).nodeType = PARSER_NODE_TYPE_CALL THEN
                ' ti was already consumed by __Parser_ParsePrimary
                dummyRes = __Parser_ConsumeStatementTerminator
                __Parser_ParseStatement = targetNode
                EXIT FUNCTION
            ELSEIF Parser_Nodes(targetNode).nodeType = PARSER_NODE_TYPE_IDENTIFIER THEN
                ' Identifier was already consumed. Check for arguments.
                DIM callNodeS AS LONG: callNodeS = Parser_NewNode(PARSER_NODE_TYPE_CALL, Parser_Nodes(targetNode).value, ti.fileName, ti.lineNumber)
                Parser_Nodes(callNodeS).rawValue = Parser_Nodes(targetNode).rawValue
                WHILE __Parser_CurrentToken <= Lexer_TokenCount _ANDALSO NOT __Parser_IsStatementBoundary(__Parser_CurrentToken)
                    DIM startSUBT AS LONG: startSUBT = __Parser_CurrentToken
                    DIM argS AS LONG: argS = __Parser_ParseExpression
                    IF argS <> 0 THEN Parser_AddChild callNodeS, argS
                    IF __Parser_Match(LEXER_TOKEN_TYPE_SYMBOL) _ANDALSO Lexer_Tokens(__Parser_CurrentToken).value = "," THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    ELSEIF __Parser_CurrentToken = startSUBT THEN
                        __Parser_CurrentToken = __Parser_CurrentToken + 1
                    END IF
                WEND
                dummyRes = __Parser_ConsumeStatementTerminator
                __Parser_ParseStatement = callNodeS
                EXIT FUNCTION
            ELSE
                ' Member access without assignment or other identifier? Rollback or skip.
                ' For now, emergency advance if we are still at the same spot.
                IF __Parser_CurrentToken = startPeekT THEN __Parser_CurrentToken = __Parser_CurrentToken + 1
                dummyRes = __Parser_ConsumeStatementTerminator
                __Parser_ParseStatement = 0
                EXIT FUNCTION
            END IF
        END IF
    ELSEIF __Parser_Consume(LEXER_TOKEN_TYPE_EOL) THEN
        ' Skip empty lines
        __Parser_ParseStatement = 0
        EXIT FUNCTION
    END IF
    
    ' Report error for unexpected tokens
    IF __Parser_CurrentToken <= Lexer_TokenCount THEN
        __Parser_ReportError "Unexpected token: " + Lexer_Tokens(__Parser_CurrentToken).value, __Parser_CurrentToken
    END IF
    __Parser_ParseStatement = 0
END FUNCTION

SUB __Parser_DumpAstNode (nodeIdx AS LONG, f AS LONG, depth AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    DIM indent AS STRING: indent = SPACE$(depth * 2)
    PRINT #f, indent + "Node " + STR$(nodeIdx) + " Type: " + STR$(node.nodeType) + " Value: '" + node.value + "'"
    
    DIM child AS LONG: child = node.firstChild
    WHILE child <> 0
        __Parser_DumpAstNode child, f, depth + 1
        child = Parser_Nodes(child).nextSibling
    WEND
END SUB

SUB Parser_Parse
    Logger_Info "Parser_Parse"
    Parser_Reset
    __Parser_ScanGlobalOptionsAndProcedures
    __Parser_CurrentToken = 1
    
    Parser_ASTRoot = Parser_NewNode(PARSER_NODE_TYPE_PROGRAM, "ROOT", "", 0)
    
    DIM lastT AS LONG
    WHILE __Parser_CurrentToken <= Lexer_TokenCount
        IF Lexer_Tokens(__Parser_CurrentToken).tokenType = LEXER_TOKEN_TYPE_EOF THEN EXIT WHILE
        
        IF __Parser_CurrentToken = lastT THEN
            ' Emergency advance!
            Logger_Error "Parser stuck at token " + STR$(__Parser_CurrentToken) + ": " + Lexer_Tokens(__Parser_CurrentToken).value
            __Parser_CurrentToken = __Parser_CurrentToken + 1
        END IF
        lastT = __Parser_CurrentToken
        
        __Parser_ClearPendingImplicitDecls
        DIM stmt AS LONG: stmt = __Parser_ParseStatement
        stmt = __Parser_WrapPendingImplicitDecls(stmt, Lexer_Tokens(lastT).fileName, Lexer_Tokens(lastT).lineNumber)
        IF stmt <> 0 THEN
            Parser_AddChild Parser_ASTRoot, stmt
        END IF
    WEND

    __Parser_ValidateLabelReferences
    __Parser_ValidateDataLabelReferences
    
    DIM astPath AS STRING: astPath = __Parser_GetProjectRoot + "internal/temp/ast.txt"
    IF _DIREXISTS(__Parser_GetProjectRoot + "internal/temp") THEN
        DIM fAST AS LONG: fAST = FREEFILE
        OPEN astPath FOR OUTPUT AS #fAST
        __Parser_DumpAstNode Parser_ASTRoot, fAST, 0
        CLOSE #fAST
    END IF
    
    Logger_Info "Parsed" + STR$(Parser_NodeCount) + " nodes."
END SUB

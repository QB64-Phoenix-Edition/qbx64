$INCLUDEONCE

'$INCLUDE:'lexer.bi'
'$INCLUDE:'symbols.bi'

TYPE ConstEval_Value
    dataType AS LONG
    stringValue AS STRING
    intValue AS _INTEGER64
    uintValue AS _UNSIGNED _INTEGER64
    floatValue AS _FLOAT
    isTypeLiteral AS _BYTE
END TYPE

DIM SHARED __ConstEval_CurrentToken AS LONG
DIM SHARED __ConstEval_StopToken AS LONG
DIM SHARED __ConstEval_ScopeName AS STRING
DIM SHARED __ConstEval_ErrorMessage AS STRING

DECLARE FUNCTION __ConstEval_ParseExpression%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseLogicalImp%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseLogicalEqv%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseLogicalXor%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseLogicalOr%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseLogicalAnd%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseNot%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseRelation%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseAdditive%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseModulo%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseIntegerDivision%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseMultiplication%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseUnary%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseExponent%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParsePrimary%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_ParseTypeLiteralValue%% (result AS ConstEval_Value)
DECLARE FUNCTION __ConstEval_InvokeFunction%% (funcName AS STRING, argValues() AS ConstEval_Value, argCount AS LONG, result AS ConstEval_Value)

FUNCTION __ConstEval_IsIntegerType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BYTE, SYMBOLS_TYPE_INTEGER, SYMBOLS_TYPE_LONG, SYMBOLS_TYPE_INTEGER64, SYMBOLS_TYPE_BIT
            __ConstEval_IsIntegerType = _TRUE
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UBIT
            __ConstEval_IsIntegerType = _TRUE
        CASE SYMBOLS_TYPE_OFFSET, SYMBOLS_TYPE_UOFFSET
            __ConstEval_IsIntegerType = _TRUE
        CASE ELSE
            __ConstEval_IsIntegerType = _FALSE
    END SELECT
END FUNCTION

FUNCTION __ConstEval_IsFloatType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_SINGLE, SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
            __ConstEval_IsFloatType = _TRUE
        CASE ELSE
            __ConstEval_IsFloatType = _FALSE
    END SELECT
END FUNCTION

FUNCTION __ConstEval_IsUnsignedType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_UBIT
            __ConstEval_IsUnsignedType = _TRUE
        CASE ELSE
            __ConstEval_IsUnsignedType = _FALSE
    END SELECT
END FUNCTION

SUB __ConstEval_SetString (result AS ConstEval_Value, value AS STRING)
    result.dataType = SYMBOLS_TYPE_STRING
    result.stringValue = value
    result.intValue = 0
    result.uintValue = 0
    result.floatValue = 0
    result.isTypeLiteral = _FALSE
END SUB

SUB __ConstEval_SetSignedInteger (result AS ConstEval_Value, dataType AS LONG, value AS _INTEGER64)
    result.dataType = dataType
    result.stringValue = ""
    result.isTypeLiteral = _FALSE

    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BYTE
            DIM tByte AS _BYTE: tByte = value
            result.intValue = tByte
            result.uintValue = tByte
            result.floatValue = tByte
        CASE SYMBOLS_TYPE_INTEGER
            DIM tInteger AS INTEGER: tInteger = value
            result.intValue = tInteger
            result.uintValue = tInteger
            result.floatValue = tInteger
        CASE SYMBOLS_TYPE_LONG
            DIM tLong AS LONG: tLong = value
            result.intValue = tLong
            result.uintValue = tLong
            result.floatValue = tLong
        CASE SYMBOLS_TYPE_INTEGER64
            DIM tInteger64 AS _INTEGER64: tInteger64 = value
            result.intValue = tInteger64
            result.uintValue = tInteger64
            result.floatValue = tInteger64
        CASE SYMBOLS_TYPE_OFFSET
            DIM tOffset AS _OFFSET: tOffset = value
            result.intValue = tOffset
            result.uintValue = tOffset
            result.floatValue = tOffset
        CASE SYMBOLS_TYPE_BIT
            DIM tBit AS _INTEGER64
            IF (value AND 1) <> 0 THEN
                tBit = -1
            ELSE
                tBit = 0
            END IF
            result.intValue = tBit
            result.uintValue = tBit
            result.floatValue = tBit
        CASE ELSE
            DIM tFallback AS LONG: tFallback = value
            result.dataType = SYMBOLS_TYPE_LONG
            result.intValue = tFallback
            result.uintValue = tFallback
            result.floatValue = tFallback
    END SELECT
END SUB

SUB __ConstEval_SetUnsignedInteger (result AS ConstEval_Value, dataType AS LONG, value AS _UNSIGNED _INTEGER64)
    result.dataType = dataType
    result.stringValue = ""
    result.isTypeLiteral = _FALSE

    SELECT CASE dataType
        CASE SYMBOLS_TYPE_UBYTE
            DIM tUByte AS _UNSIGNED _BYTE: tUByte = value
            result.uintValue = tUByte
            result.intValue = tUByte
            result.floatValue = tUByte
        CASE SYMBOLS_TYPE_UINTEGER
            DIM tUInteger AS _UNSIGNED INTEGER: tUInteger = value
            result.uintValue = tUInteger
            result.intValue = tUInteger
            result.floatValue = tUInteger
        CASE SYMBOLS_TYPE_ULONG
            DIM tULong AS _UNSIGNED LONG: tULong = value
            result.uintValue = tULong
            result.intValue = tULong
            result.floatValue = tULong
        CASE SYMBOLS_TYPE_UINTEGER64
            DIM tUInteger64 AS _UNSIGNED _INTEGER64: tUInteger64 = value
            result.uintValue = tUInteger64
            result.intValue = tUInteger64
            result.floatValue = tUInteger64
        CASE SYMBOLS_TYPE_UOFFSET
            DIM tUOffset AS _UNSIGNED _OFFSET: tUOffset = value
            result.uintValue = tUOffset
            result.intValue = tUOffset
            result.floatValue = tUOffset
        CASE SYMBOLS_TYPE_UBIT
            DIM tUBit AS _UNSIGNED _INTEGER64: tUBit = (value AND 1)
            result.uintValue = tUBit
            result.intValue = tUBit
            result.floatValue = tUBit
        CASE ELSE
            __ConstEval_SetSignedInteger result, dataType, value
    END SELECT
END SUB

SUB __ConstEval_SetFloat (result AS ConstEval_Value, dataType AS LONG, value AS _FLOAT)
    result.dataType = dataType
    result.stringValue = ""
    result.isTypeLiteral = _FALSE

    SELECT CASE dataType
        CASE SYMBOLS_TYPE_SINGLE
            DIM tSingle AS SINGLE: tSingle = value
            result.floatValue = tSingle
            result.intValue = tSingle
            result.uintValue = tSingle
        CASE SYMBOLS_TYPE_DOUBLE
            DIM tDouble AS DOUBLE: tDouble = value
            result.floatValue = tDouble
            result.intValue = tDouble
            result.uintValue = tDouble
        CASE ELSE
            DIM tFloat AS _FLOAT: tFloat = value
            result.dataType = SYMBOLS_TYPE_FLOAT
            result.floatValue = tFloat
            result.intValue = tFloat
            result.uintValue = tFloat
    END SELECT
END SUB

SUB __ConstEval_SetTypeLiteral (result AS ConstEval_Value, dataType AS LONG)
    result.dataType = dataType
    result.stringValue = ""
    result.intValue = 0
    result.uintValue = 0
    result.floatValue = 0
    result.isTypeLiteral = _TRUE
END SUB

FUNCTION __ConstEval_GetNumericAsFloat## (value AS ConstEval_Value)
    IF __ConstEval_IsFloatType(value.dataType) THEN
        __ConstEval_GetNumericAsFloat = value.floatValue
    ELSEIF __ConstEval_IsUnsignedType(value.dataType) THEN
        __ConstEval_GetNumericAsFloat = value.uintValue
    ELSE
        __ConstEval_GetNumericAsFloat = value.intValue
    END IF
END FUNCTION

FUNCTION __ConstEval_GetNumericAsSigned&& (value AS ConstEval_Value)
    IF __ConstEval_IsFloatType(value.dataType) THEN
        DIM tFloat AS _INTEGER64: tFloat = value.floatValue
        __ConstEval_GetNumericAsSigned = tFloat
    ELSE
        __ConstEval_GetNumericAsSigned = value.intValue
    END IF
END FUNCTION

FUNCTION __ConstEval_GetNumericAsUnsigned~&& (value AS ConstEval_Value)
    IF __ConstEval_IsFloatType(value.dataType) THEN
        DIM tFloat AS _UNSIGNED _INTEGER64: tFloat = value.floatValue
        __ConstEval_GetNumericAsUnsigned = tFloat
    ELSE
        __ConstEval_GetNumericAsUnsigned = value.uintValue
    END IF
END FUNCTION

SUB __ConstEval_CastValue (inputValue AS ConstEval_Value, targetType AS LONG, result AS ConstEval_Value)
    IF targetType = SYMBOLS_TYPE_STRING THEN
        __ConstEval_SetString result, inputValue.stringValue
        EXIT SUB
    END IF

    IF __ConstEval_IsFloatType(targetType) THEN
        __ConstEval_SetFloat result, targetType, __ConstEval_GetNumericAsFloat(inputValue)
    ELSEIF __ConstEval_IsUnsignedType(targetType) THEN
        IF __ConstEval_IsFloatType(inputValue.dataType) THEN
            DIM fromFloat AS _UNSIGNED _INTEGER64: fromFloat = inputValue.floatValue
            __ConstEval_SetUnsignedInteger result, targetType, fromFloat
        ELSEIF __ConstEval_IsUnsignedType(inputValue.dataType) THEN
            __ConstEval_SetUnsignedInteger result, targetType, inputValue.uintValue
        ELSE
            DIM fromSigned AS _UNSIGNED _INTEGER64: fromSigned = inputValue.intValue
            __ConstEval_SetUnsignedInteger result, targetType, fromSigned
        END IF
    ELSE
        IF __ConstEval_IsFloatType(inputValue.dataType) THEN
            DIM fromFloatSigned AS _INTEGER64: fromFloatSigned = inputValue.floatValue
            __ConstEval_SetSignedInteger result, targetType, fromFloatSigned
        ELSEIF __ConstEval_IsUnsignedType(inputValue.dataType) THEN
            DIM fromUnsigned AS _INTEGER64: fromUnsigned = inputValue.uintValue
            __ConstEval_SetSignedInteger result, targetType, fromUnsigned
        ELSE
            __ConstEval_SetSignedInteger result, targetType, inputValue.intValue
        END IF
    END IF
END SUB

FUNCTION __ConstEval_PromoteNumericType%% (leftType AS LONG, rightType AS LONG)
    IF leftType = SYMBOLS_TYPE_FLOAT _ORELSE rightType = SYMBOLS_TYPE_FLOAT THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_FLOAT
    ELSEIF leftType = SYMBOLS_TYPE_DOUBLE _ORELSE rightType = SYMBOLS_TYPE_DOUBLE THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_DOUBLE
    ELSEIF leftType = SYMBOLS_TYPE_SINGLE _ORELSE rightType = SYMBOLS_TYPE_SINGLE THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_SINGLE
    ELSEIF leftType = SYMBOLS_TYPE_UOFFSET _ORELSE rightType = SYMBOLS_TYPE_UOFFSET THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_UOFFSET
    ELSEIF leftType = SYMBOLS_TYPE_OFFSET _ORELSE rightType = SYMBOLS_TYPE_OFFSET THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_OFFSET
    ELSEIF leftType = SYMBOLS_TYPE_UINTEGER64 _ORELSE rightType = SYMBOLS_TYPE_UINTEGER64 THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_UINTEGER64
    ELSEIF leftType = SYMBOLS_TYPE_INTEGER64 _ORELSE rightType = SYMBOLS_TYPE_INTEGER64 THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_INTEGER64
    ELSEIF leftType = SYMBOLS_TYPE_ULONG _ORELSE rightType = SYMBOLS_TYPE_ULONG THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_ULONG
    ELSEIF leftType = SYMBOLS_TYPE_LONG _ORELSE rightType = SYMBOLS_TYPE_LONG THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_LONG
    ELSEIF leftType = SYMBOLS_TYPE_UINTEGER _ORELSE rightType = SYMBOLS_TYPE_UINTEGER THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_UINTEGER
    ELSEIF leftType = SYMBOLS_TYPE_INTEGER _ORELSE rightType = SYMBOLS_TYPE_INTEGER THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_INTEGER
    ELSEIF leftType = SYMBOLS_TYPE_UBYTE _ORELSE rightType = SYMBOLS_TYPE_UBYTE THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_UBYTE
    ELSEIF leftType = SYMBOLS_TYPE_BYTE _ORELSE rightType = SYMBOLS_TYPE_BYTE THEN
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_BYTE
    ELSE
        __ConstEval_PromoteNumericType = SYMBOLS_TYPE_LONG
    END IF
END FUNCTION

FUNCTION __ConstEval_ToQbBool&& (condition AS _BYTE)
    IF condition THEN
        __ConstEval_ToQbBool = -1
    ELSE
        __ConstEval_ToQbBool = 0
    END IF
END FUNCTION

FUNCTION __ConstEval_TokenIsDelimiter%% (tokenIdx AS LONG)
    IF tokenIdx >= __ConstEval_StopToken THEN
        __ConstEval_TokenIsDelimiter = _TRUE
        EXIT FUNCTION
    END IF

    DIM token AS Lexer_Token: token = Lexer_Tokens(tokenIdx)
    IF token.tokenType = LEXER_TOKEN_TYPE_SYMBOL THEN
        IF token.value = "," _ORELSE token.value = ")" THEN
            __ConstEval_TokenIsDelimiter = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    __ConstEval_TokenIsDelimiter = _FALSE
END FUNCTION

FUNCTION __ConstEval_EscapeString$ (value AS STRING)
    DIM result AS STRING
    DIM i AS LONG
    FOR i = 1 TO LEN(value)
        DIM c AS LONG: c = ASC(value, i)
        SELECT CASE c
            CASE _ASC_QUOTE
                result = result + _CHR_BACKSLASH + _CHR_QUOTE
            CASE _ASC_BACKSLASH
                result = result + "\\"
            CASE _ASC_SPACE TO _ASC_TILDE
                result = result + CHR$(c)
            CASE ELSE
                DIM octValue AS STRING: octValue = OCT$(c)
                WHILE LEN(octValue) < 3
                    octValue = "0" + octValue
                WEND
                result = result + "\" + octValue
        END SELECT
    NEXT
    __ConstEval_EscapeString = result
END FUNCTION

FUNCTION __ConstEval_FormatNumberToken$ (literalValue AS STRING)
    DIM upperLiteral AS STRING: upperLiteral = UCASE$(literalValue)
    IF RIGHT$(upperLiteral, 1) = "!" _ANDALSO INSTR(upperLiteral, "E") = 0 THEN
        __ConstEval_FormatNumberToken = LEFT$(upperLiteral, LEN(upperLiteral) - 1) + "E+0," + upperLiteral
    ELSE
        __ConstEval_FormatNumberToken = upperLiteral
    END IF
END FUNCTION

FUNCTION __ConstEval_FormatToken$ (tokenIdx AS LONG)
    DIM token AS Lexer_Token: token = Lexer_Tokens(tokenIdx)
    SELECT CASE token.tokenType
        CASE LEXER_TOKEN_TYPE_STRING_LITERAL
            __ConstEval_FormatToken = _CHR_QUOTE + __ConstEval_EscapeString(token.value) + _CHR_QUOTE + "," + _TRIM$(STR$(LEN(token.value)))
        CASE LEXER_TOKEN_TYPE_NUMBER_LITERAL
            __ConstEval_FormatToken = __ConstEval_FormatNumberToken(token.value)
        CASE LEXER_TOKEN_TYPE_IDENTIFIER, LEXER_TOKEN_TYPE_KEYWORD
            __ConstEval_FormatToken = UCASE$(token.value)
        CASE ELSE
            __ConstEval_FormatToken = token.value
    END SELECT
END FUNCTION

FUNCTION ConstEval_FormatLine$ (startToken AS LONG, endToken AS LONG)
    DIM result AS STRING
    DIM i AS LONG
    FOR i = startToken TO endToken - 1
        DIM part AS STRING: part = __ConstEval_FormatToken(i)
        IF LEN(part) > 0 THEN
            IF LEN(result) > 0 THEN result = result + " "
            result = result + part
        END IF
    NEXT
    ConstEval_FormatLine = result
END FUNCTION

SUB ConstEval_ReportError (message AS STRING, lineNumber AS LONG, lineText AS STRING)
    _ECHO ""
    _ECHO message
    _ECHO "Caused by (or after):"
    _ECHO "LINE " + _TRIM$(STR$(lineNumber)) + ":" + lineText
    SYSTEM 1
END SUB

FUNCTION __ConstEval_ParseDecimalNumber%% (literalValue AS STRING, result AS ConstEval_Value)
    DIM suffixType AS LONG: suffixType = Symbols_GetTypeFromSuffix(literalValue, SYMBOLS_TYPE_UNKNOWN)
    DIM upperLiteral AS STRING: upperLiteral = UCASE$(literalValue)

    IF suffixType = SYMBOLS_TYPE_OFFSET _ORELSE suffixType = SYMBOLS_TYPE_UOFFSET THEN
        __ConstEval_ErrorMessage = "Cannot use _OFFSET symbols after numbers"
        __ConstEval_ParseDecimalNumber = _FALSE
        EXIT FUNCTION
    END IF

    DIM explicitSuffix AS STRING: explicitSuffix = Symbols_GetSuffix(literalValue)
    DIM baseLiteral AS STRING: baseLiteral = literalValue
    IF LEN(explicitSuffix) > 0 THEN
        baseLiteral = LEFT$(literalValue, LEN(literalValue) - LEN(explicitSuffix))
    END IF

    IF INSTR(upperLiteral, "F") > 0 _ORELSE suffixType = SYMBOLS_TYPE_FLOAT THEN
        __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, VAL(baseLiteral)
        __ConstEval_ParseDecimalNumber = _TRUE
        EXIT FUNCTION
    END IF

    IF INSTR(upperLiteral, "E") > 0 _ORELSE suffixType = SYMBOLS_TYPE_SINGLE THEN
        __ConstEval_SetFloat result, SYMBOLS_TYPE_SINGLE, VAL(baseLiteral)
        __ConstEval_ParseDecimalNumber = _TRUE
        EXIT FUNCTION
    END IF

    IF INSTR(upperLiteral, "D") > 0 _ORELSE INSTR(upperLiteral, ".") > 0 _ORELSE suffixType = SYMBOLS_TYPE_DOUBLE THEN
        __ConstEval_SetFloat result, SYMBOLS_TYPE_DOUBLE, VAL(baseLiteral)
        __ConstEval_ParseDecimalNumber = _TRUE
        EXIT FUNCTION
    END IF

    IF suffixType = SYMBOLS_TYPE_UNKNOWN THEN
        suffixType = SYMBOLS_TYPE_INTEGER64
    END IF

    IF __ConstEval_IsUnsignedType(suffixType) THEN
        __ConstEval_SetUnsignedInteger result, suffixType, VAL(baseLiteral, _UNSIGNED _INTEGER64)
    ELSE
        __ConstEval_SetSignedInteger result, suffixType, VAL(baseLiteral, _INTEGER64)
    END IF

    __ConstEval_ParseDecimalNumber = _TRUE
END FUNCTION

FUNCTION __ConstEval_DigitCount%% (literalValue AS STRING)
    DIM count AS LONG
    DIM i AS LONG
    FOR i = 3 TO LEN(literalValue)
        DIM c AS LONG: c = ASC(literalValue, i)
        IF (c >= ASC("0") AND c <= ASC("9")) _ORELSE (c >= ASC("A") AND c <= ASC("F")) _ORELSE (c >= ASC("a") AND c <= ASC("f")) THEN
            count = count + 1
        END IF
    NEXT
    __ConstEval_DigitCount = count
END FUNCTION

FUNCTION __ConstEval_DefaultBaseType%% (literalValue AS STRING)
    DIM upperLiteral AS STRING: upperLiteral = UCASE$(literalValue)
    DIM digitCount AS LONG: digitCount = __ConstEval_DigitCount(upperLiteral)

    IF LEFT$(upperLiteral, 2) = "&H" THEN
        IF digitCount <= 4 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER
        ELSEIF digitCount <= 8 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_LONG
        ELSE
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER64
        END IF
    ELSEIF LEFT$(upperLiteral, 2) = "&B" THEN
        IF digitCount <= 16 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER
        ELSEIF digitCount <= 32 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_LONG
        ELSE
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER64
        END IF
    ELSE
        IF digitCount <= 6 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER
        ELSEIF digitCount <= 11 THEN
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_LONG
        ELSE
            __ConstEval_DefaultBaseType = SYMBOLS_TYPE_INTEGER64
        END IF
    END IF
END FUNCTION

FUNCTION __ConstEval_ParseRadixNumber%% (literalValue AS STRING, result AS ConstEval_Value)
    DIM suffixType AS LONG: suffixType = Symbols_GetTypeFromSuffix(literalValue, SYMBOLS_TYPE_UNKNOWN)
    DIM upperLiteral AS STRING: upperLiteral = UCASE$(literalValue)

    IF suffixType = SYMBOLS_TYPE_OFFSET _ORELSE suffixType = SYMBOLS_TYPE_UOFFSET THEN
        __ConstEval_ErrorMessage = "Cannot use _OFFSET symbols after numbers"
        __ConstEval_ParseRadixNumber = _FALSE
        EXIT FUNCTION
    END IF

    DIM explicitSuffix AS STRING: explicitSuffix = Symbols_GetSuffix(literalValue)
    DIM baseLiteral AS STRING: baseLiteral = upperLiteral
    IF LEN(explicitSuffix) > 0 THEN
        baseLiteral = LEFT$(upperLiteral, LEN(upperLiteral) - LEN(explicitSuffix))
    END IF

    IF suffixType = SYMBOLS_TYPE_UNKNOWN THEN
        suffixType = __ConstEval_DefaultBaseType(baseLiteral)
    END IF

    DIM rawValue AS _UNSIGNED _INTEGER64: rawValue = VAL(baseLiteral, _UNSIGNED _INTEGER64)
    IF __ConstEval_IsUnsignedType(suffixType) THEN
        __ConstEval_SetUnsignedInteger result, suffixType, rawValue
    ELSE
        __ConstEval_SetUnsignedInteger result, suffixType, rawValue
    END IF

    __ConstEval_ParseRadixNumber = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseNumberToken%% (literalValue AS STRING, result AS ConstEval_Value)
    IF LEN(literalValue) >= 2 THEN
        IF LEFT$(UCASE$(literalValue), 2) = "&H" _ORELSE LEFT$(UCASE$(literalValue), 2) = "&B" _ORELSE LEFT$(UCASE$(literalValue), 2) = "&O" THEN
            __ConstEval_ParseNumberToken = __ConstEval_ParseRadixNumber(literalValue, result)
            EXIT FUNCTION
        END IF
    END IF

    __ConstEval_ParseNumberToken = __ConstEval_ParseDecimalNumber(literalValue, result)
END FUNCTION

FUNCTION __ConstEval_CurrentTokenUpper$ ()
    IF __ConstEval_CurrentToken >= __ConstEval_StopToken THEN
        __ConstEval_CurrentTokenUpper = ""
    ELSE
        __ConstEval_CurrentTokenUpper = UCASE$(Lexer_Tokens(__ConstEval_CurrentToken).value)
    END IF
END FUNCTION

FUNCTION __ConstEval_PeekTokenValue$ ()
    IF __ConstEval_TokenIsDelimiter(__ConstEval_CurrentToken) THEN
        __ConstEval_PeekTokenValue = ""
    ELSE
        __ConstEval_PeekTokenValue = __ConstEval_CurrentTokenUpper
    END IF
END FUNCTION

FUNCTION __ConstEval_ParseExpression%% (result AS ConstEval_Value)
    __ConstEval_ParseExpression = __ConstEval_ParseLogicalImp(result)
END FUNCTION

FUNCTION __ConstEval_ParseLogicalImp%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseLogicalEqv(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "IMP"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseLogicalEqv(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'IMP'"
            EXIT FUNCTION
        END IF
        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, (NOT __ConstEval_GetNumericAsSigned(result)) OR __ConstEval_GetNumericAsSigned(rightValue)
    LOOP

    __ConstEval_ParseLogicalImp = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseLogicalEqv%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseLogicalXor(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "EQV"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseLogicalXor(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'EQV'"
            EXIT FUNCTION
        END IF
        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, NOT (__ConstEval_GetNumericAsSigned(result) XOR __ConstEval_GetNumericAsSigned(rightValue))
    LOOP

    __ConstEval_ParseLogicalEqv = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseLogicalXor%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseLogicalOr(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "XOR"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseLogicalOr(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'XOR'"
            EXIT FUNCTION
        END IF
        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, __ConstEval_GetNumericAsSigned(result) XOR __ConstEval_GetNumericAsSigned(rightValue)
    LOOP

    __ConstEval_ParseLogicalXor = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseLogicalOr%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseLogicalAnd(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "OR"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseLogicalAnd(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'OR'"
            EXIT FUNCTION
        END IF
        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, __ConstEval_GetNumericAsSigned(result) OR __ConstEval_GetNumericAsSigned(rightValue)
    LOOP

    __ConstEval_ParseLogicalOr = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseLogicalAnd%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseNot(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "AND"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseNot(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'AND'"
            EXIT FUNCTION
        END IF
        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, __ConstEval_GetNumericAsSigned(result) AND __ConstEval_GetNumericAsSigned(rightValue)
    LOOP

    __ConstEval_ParseLogicalAnd = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseNot%% (result AS ConstEval_Value)
    IF __ConstEval_PeekTokenValue = "NOT" THEN
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM operandToken AS LONG: operandToken = __ConstEval_CurrentToken
        IF NOT __ConstEval_ParseRelation(result) THEN
            __ConstEval_ErrorMessage = "Expected variable/value after 'NOT'"
            EXIT FUNCTION
        END IF

        IF result.dataType = SYMBOLS_TYPE_STRING THEN
            __ConstEval_ErrorMessage = "Unexpected element '" + __ConstEval_FormatToken(operandToken) + "'"
            EXIT FUNCTION
        END IF

        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, NOT __ConstEval_GetNumericAsSigned(result)
        __ConstEval_ParseNot = _TRUE
        EXIT FUNCTION
    END IF

    __ConstEval_ParseNot = __ConstEval_ParseRelation(result)
END FUNCTION

FUNCTION __ConstEval_ParseRelation%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseAdditive(result) THEN EXIT FUNCTION

    DIM op AS STRING: op = __ConstEval_PeekTokenValue
    IF op = "=" _ORELSE op = "<>" _ORELSE op = "><" _ORELSE op = "<" _ORELSE op = ">" _ORELSE op = "<=" _ORELSE op = ">=" _ORELSE op = "=<" _ORELSE op = "=>" THEN
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseAdditive(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '" + op + "'"
            EXIT FUNCTION
        END IF

        DIM cmpResult AS _BYTE
        IF result.dataType = SYMBOLS_TYPE_STRING _ANDALSO rightValue.dataType = SYMBOLS_TYPE_STRING THEN
            SELECT CASE op
                CASE "=", "=<", "=>"
                    cmpResult = (result.stringValue = rightValue.stringValue)
                CASE "<>", "><"
                    cmpResult = (result.stringValue <> rightValue.stringValue)
                CASE "<", "<="
                    cmpResult = (result.stringValue < rightValue.stringValue)
                CASE ">", ">="
                    cmpResult = (result.stringValue > rightValue.stringValue)
            END SELECT
        ELSEIF __ConstEval_IsFloatType(result.dataType) _ORELSE __ConstEval_IsFloatType(rightValue.dataType) THEN
            DIM leftFloat AS _FLOAT: leftFloat = __ConstEval_GetNumericAsFloat(result)
            DIM rightFloat AS _FLOAT: rightFloat = __ConstEval_GetNumericAsFloat(rightValue)
            SELECT CASE op
                CASE "=": cmpResult = (leftFloat = rightFloat)
                CASE "<>", "><": cmpResult = (leftFloat <> rightFloat)
                CASE "<", "=<": cmpResult = (leftFloat < rightFloat)
                CASE ">", "=>": cmpResult = (leftFloat > rightFloat)
                CASE "<=": cmpResult = (leftFloat <= rightFloat)
                CASE ">=": cmpResult = (leftFloat >= rightFloat)
            END SELECT
        ELSEIF __ConstEval_IsUnsignedType(result.dataType) _ORELSE __ConstEval_IsUnsignedType(rightValue.dataType) THEN
            DIM leftUnsigned AS _UNSIGNED _INTEGER64: leftUnsigned = __ConstEval_GetNumericAsUnsigned(result)
            DIM rightUnsigned AS _UNSIGNED _INTEGER64: rightUnsigned = __ConstEval_GetNumericAsUnsigned(rightValue)
            SELECT CASE op
                CASE "=": cmpResult = (leftUnsigned = rightUnsigned)
                CASE "<>", "><": cmpResult = (leftUnsigned <> rightUnsigned)
                CASE "<", "=<": cmpResult = (leftUnsigned < rightUnsigned)
                CASE ">", "=>": cmpResult = (leftUnsigned > rightUnsigned)
                CASE "<=": cmpResult = (leftUnsigned <= rightUnsigned)
                CASE ">=": cmpResult = (leftUnsigned >= rightUnsigned)
            END SELECT
        ELSE
            DIM leftSigned AS _INTEGER64: leftSigned = __ConstEval_GetNumericAsSigned(result)
            DIM rightSigned AS _INTEGER64: rightSigned = __ConstEval_GetNumericAsSigned(rightValue)
            SELECT CASE op
                CASE "=": cmpResult = (leftSigned = rightSigned)
                CASE "<>", "><": cmpResult = (leftSigned <> rightSigned)
                CASE "<", "=<": cmpResult = (leftSigned < rightSigned)
                CASE ">", "=>": cmpResult = (leftSigned > rightSigned)
                CASE "<=": cmpResult = (leftSigned <= rightSigned)
                CASE ">=": cmpResult = (leftSigned >= rightSigned)
            END SELECT
        END IF

        __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, __ConstEval_ToQbBool(cmpResult)
    END IF

    __ConstEval_ParseRelation = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseAdditive%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseModulo(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "+" _ORELSE __ConstEval_PeekTokenValue = "-"
        DIM op AS STRING: op = __ConstEval_PeekTokenValue
        DIM opToken AS LONG: opToken = __ConstEval_CurrentToken
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rhsToken AS LONG: rhsToken = __ConstEval_CurrentToken
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseModulo(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '" + op + "'"
            EXIT FUNCTION
        END IF

        IF result.dataType = SYMBOLS_TYPE_STRING _ORELSE rightValue.dataType = SYMBOLS_TYPE_STRING THEN
            IF op <> "+" THEN
                __ConstEval_ErrorMessage = "Unexpected element '" + Lexer_Tokens(opToken).value + "'"
                EXIT FUNCTION
            END IF
            IF result.dataType <> SYMBOLS_TYPE_STRING _ORELSE rightValue.dataType <> SYMBOLS_TYPE_STRING THEN
                __ConstEval_ErrorMessage = "Unexpected element '" + __ConstEval_FormatToken(rhsToken) + "'"
                EXIT FUNCTION
            END IF
            __ConstEval_SetString result, result.stringValue + rightValue.stringValue
        ELSEIF __ConstEval_IsFloatType(result.dataType) _ORELSE __ConstEval_IsFloatType(rightValue.dataType) THEN
            DIM resultTypeFloat AS LONG: resultTypeFloat = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
            IF op = "+" THEN
                __ConstEval_SetFloat result, resultTypeFloat, __ConstEval_GetNumericAsFloat(result) + __ConstEval_GetNumericAsFloat(rightValue)
            ELSE
                __ConstEval_SetFloat result, resultTypeFloat, __ConstEval_GetNumericAsFloat(result) - __ConstEval_GetNumericAsFloat(rightValue)
            END IF
        ELSE
            DIM resultTypeInt AS LONG: resultTypeInt = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
            IF __ConstEval_IsUnsignedType(resultTypeInt) THEN
                IF op = "+" THEN
                    __ConstEval_SetUnsignedInteger result, resultTypeInt, __ConstEval_GetNumericAsUnsigned(result) + __ConstEval_GetNumericAsUnsigned(rightValue)
                ELSE
                    __ConstEval_SetUnsignedInteger result, resultTypeInt, __ConstEval_GetNumericAsUnsigned(result) - __ConstEval_GetNumericAsUnsigned(rightValue)
                END IF
            ELSE
                IF op = "+" THEN
                    __ConstEval_SetSignedInteger result, resultTypeInt, __ConstEval_GetNumericAsSigned(result) + __ConstEval_GetNumericAsSigned(rightValue)
                ELSE
                    __ConstEval_SetSignedInteger result, resultTypeInt, __ConstEval_GetNumericAsSigned(result) - __ConstEval_GetNumericAsSigned(rightValue)
                END IF
            END IF
        END IF
    LOOP

    __ConstEval_ParseAdditive = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseModulo%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseIntegerDivision(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "MOD"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseIntegerDivision(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after 'MOD'"
            EXIT FUNCTION
        END IF

        DIM resultType AS LONG: resultType = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
        IF __ConstEval_IsUnsignedType(resultType) THEN
            __ConstEval_SetUnsignedInteger result, resultType, __ConstEval_GetNumericAsUnsigned(result) MOD __ConstEval_GetNumericAsUnsigned(rightValue)
        ELSE
            __ConstEval_SetSignedInteger result, resultType, __ConstEval_GetNumericAsSigned(result) MOD __ConstEval_GetNumericAsSigned(rightValue)
        END IF
    LOOP

    __ConstEval_ParseModulo = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseIntegerDivision%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseMultiplication(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "\"
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseMultiplication(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '\' "
            EXIT FUNCTION
        END IF

        DIM resultType AS LONG: resultType = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
        IF __ConstEval_IsUnsignedType(resultType) THEN
            __ConstEval_SetUnsignedInteger result, resultType, __ConstEval_GetNumericAsUnsigned(result) \ __ConstEval_GetNumericAsUnsigned(rightValue)
        ELSE
            __ConstEval_SetSignedInteger result, resultType, __ConstEval_GetNumericAsSigned(result) \ __ConstEval_GetNumericAsSigned(rightValue)
        END IF
    LOOP

    __ConstEval_ParseIntegerDivision = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseMultiplication%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParseUnary(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "*" _ORELSE __ConstEval_PeekTokenValue = "/"
        DIM op AS STRING: op = __ConstEval_PeekTokenValue
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseUnary(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '" + op + "'"
            EXIT FUNCTION
        END IF

        IF op = "/" THEN
            DIM divisionType AS LONG: divisionType = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
            IF divisionType = SYMBOLS_TYPE_LONG _ORELSE divisionType = SYMBOLS_TYPE_INTEGER _ORELSE divisionType = SYMBOLS_TYPE_BYTE _ORELSE divisionType = SYMBOLS_TYPE_ULONG _ORELSE divisionType = SYMBOLS_TYPE_UINTEGER _ORELSE divisionType = SYMBOLS_TYPE_UBYTE _ORELSE divisionType = SYMBOLS_TYPE_INTEGER64 _ORELSE divisionType = SYMBOLS_TYPE_UINTEGER64 _ORELSE divisionType = SYMBOLS_TYPE_OFFSET _ORELSE divisionType = SYMBOLS_TYPE_UOFFSET THEN
                divisionType = SYMBOLS_TYPE_DOUBLE
            END IF
            __ConstEval_SetFloat result, divisionType, __ConstEval_GetNumericAsFloat(result) / __ConstEval_GetNumericAsFloat(rightValue)
        ELSEIF __ConstEval_IsFloatType(result.dataType) _ORELSE __ConstEval_IsFloatType(rightValue.dataType) THEN
            DIM floatType AS LONG: floatType = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
            __ConstEval_SetFloat result, floatType, __ConstEval_GetNumericAsFloat(result) * __ConstEval_GetNumericAsFloat(rightValue)
        ELSE
            DIM resultType AS LONG: resultType = __ConstEval_PromoteNumericType(result.dataType, rightValue.dataType)
            IF __ConstEval_IsUnsignedType(resultType) THEN
                __ConstEval_SetUnsignedInteger result, resultType, __ConstEval_GetNumericAsUnsigned(result) * __ConstEval_GetNumericAsUnsigned(rightValue)
            ELSE
                __ConstEval_SetSignedInteger result, resultType, __ConstEval_GetNumericAsSigned(result) * __ConstEval_GetNumericAsSigned(rightValue)
            END IF
        END IF
    LOOP

    __ConstEval_ParseMultiplication = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParseUnary%% (result AS ConstEval_Value)
    IF __ConstEval_PeekTokenValue = "-" THEN
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        IF NOT __ConstEval_ParseUnary(result) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '-'"
            EXIT FUNCTION
        END IF

        IF __ConstEval_IsFloatType(result.dataType) THEN
            __ConstEval_SetFloat result, result.dataType, -__ConstEval_GetNumericAsFloat(result)
        ELSEIF __ConstEval_IsUnsignedType(result.dataType) THEN
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, -__ConstEval_GetNumericAsUnsigned(result)
        ELSE
            __ConstEval_SetSignedInteger result, result.dataType, -__ConstEval_GetNumericAsSigned(result)
        END IF

        __ConstEval_ParseUnary = _TRUE
        EXIT FUNCTION
    END IF

    __ConstEval_ParseUnary = __ConstEval_ParseExponent(result)
END FUNCTION

FUNCTION __ConstEval_ParseExponent%% (result AS ConstEval_Value)
    IF NOT __ConstEval_ParsePrimary(result) THEN EXIT FUNCTION

    DO WHILE __ConstEval_PeekTokenValue = "^" _ORELSE __ConstEval_PeekTokenValue = "ROOT"
        DIM op AS STRING: op = __ConstEval_PeekTokenValue
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        DIM rightValue AS ConstEval_Value
        IF NOT __ConstEval_ParseUnary(rightValue) THEN
            IF LEN(__ConstEval_ErrorMessage) = 0 THEN __ConstEval_ErrorMessage = "Expected variable/value after '" + op + "'"
            EXIT FUNCTION
        END IF

        IF op = "^" THEN
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, __ConstEval_GetNumericAsFloat(result) ^ __ConstEval_GetNumericAsFloat(rightValue)
        ELSE
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, __ConstEval_GetNumericAsFloat(result) ^ (1## / __ConstEval_GetNumericAsFloat(rightValue))
        END IF
    LOOP

    __ConstEval_ParseExponent = _TRUE
END FUNCTION

FUNCTION __ConstEval_ParsePrimary%% (result AS ConstEval_Value)
    IF __ConstEval_TokenIsDelimiter(__ConstEval_CurrentToken) THEN EXIT FUNCTION

    DIM token AS Lexer_Token: token = Lexer_Tokens(__ConstEval_CurrentToken)
    DIM upperValue AS STRING: upperValue = UCASE$(token.value)

    IF token.tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO token.value = "(" THEN
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        IF NOT __ConstEval_ParseExpression(result) THEN EXIT FUNCTION
        IF __ConstEval_CurrentToken >= __ConstEval_StopToken _ORELSE Lexer_Tokens(__ConstEval_CurrentToken).value <> ")" THEN
            __ConstEval_ErrorMessage = "Unexpected element '('"
            EXIT FUNCTION
        END IF
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        __ConstEval_ParsePrimary = _TRUE
        EXIT FUNCTION
    END IF

    IF token.tokenType = LEXER_TOKEN_TYPE_STRING_LITERAL THEN
        __ConstEval_SetString result, token.value
        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        __ConstEval_ParsePrimary = _TRUE
        EXIT FUNCTION
    END IF

    IF token.tokenType = LEXER_TOKEN_TYPE_NUMBER_LITERAL THEN
        IF __ConstEval_ParseNumberToken(token.value, result) THEN
            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
            __ConstEval_ParsePrimary = _TRUE
        END IF
        EXIT FUNCTION
    END IF

    IF token.tokenType = LEXER_TOKEN_TYPE_IDENTIFIER _ORELSE token.tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
        DIM normalizedName AS STRING: normalizedName = UCASE$(__Symbols_StripSuffix(token.value))
        IF __ConstEval_CurrentToken + 1 < __ConstEval_StopToken THEN
            IF Lexer_Tokens(__ConstEval_CurrentToken + 1).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__ConstEval_CurrentToken + 1).value = "(" THEN
                DIM argValues(1 TO 8) AS ConstEval_Value
                DIM argCount AS LONG
                __ConstEval_CurrentToken = __ConstEval_CurrentToken + 2
                IF __ConstEval_CurrentToken < __ConstEval_StopToken THEN
                    IF Lexer_Tokens(__ConstEval_CurrentToken).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__ConstEval_CurrentToken).value = ")" THEN
                        __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
                        __ConstEval_ParsePrimary = __ConstEval_InvokeFunction(normalizedName, argValues(), 0, result)
                        EXIT FUNCTION
                    END IF
                END IF

                DO
                    argCount = argCount + 1
                    IF argCount > UBOUND(argValues) THEN
                        __ConstEval_ErrorMessage = "Unexpected element '" + normalizedName + "'"
                        EXIT FUNCTION
                    END IF

                    IF normalizedName = "LEN" _ANDALSO argCount = 1 THEN
                        IF NOT __ConstEval_ParseTypeLiteralValue(argValues(argCount)) THEN
                            IF NOT __ConstEval_ParseExpression(argValues(argCount)) THEN EXIT FUNCTION
                        END IF
                    ELSE
                        IF NOT __ConstEval_ParseExpression(argValues(argCount)) THEN EXIT FUNCTION
                    END IF

                    IF __ConstEval_CurrentToken < __ConstEval_StopToken THEN
                        IF Lexer_Tokens(__ConstEval_CurrentToken).tokenType = LEXER_TOKEN_TYPE_SYMBOL _ANDALSO Lexer_Tokens(__ConstEval_CurrentToken).value = "," THEN
                            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
                        ELSE
                            EXIT DO
                        END IF
                    ELSE
                        EXIT DO
                    END IF
                LOOP

                IF __ConstEval_CurrentToken >= __ConstEval_StopToken _ORELSE Lexer_Tokens(__ConstEval_CurrentToken).value <> ")" THEN
                    __ConstEval_ErrorMessage = "Unexpected element '" + normalizedName + "'"
                    EXIT FUNCTION
                END IF
                __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1

                __ConstEval_ParsePrimary = __ConstEval_InvokeFunction(normalizedName, argValues(), argCount, result)
                EXIT FUNCTION
            END IF
        END IF

        IF normalizedName = "_PI" THEN
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _PI
            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
            __ConstEval_ParsePrimary = _TRUE
            EXIT FUNCTION
        END IF

        DIM constIdx AS LONG: constIdx = Symbols_GetScopedConstIdx(__ConstEval_ScopeName, token.value)
        IF constIdx <> 0 THEN
            IF Symbols_Symbols(constIdx).dataType = SYMBOLS_TYPE_STRING THEN
                __ConstEval_SetString result, Symbols_Symbols(constIdx).constStringValue
            ELSEIF __ConstEval_IsFloatType(Symbols_Symbols(constIdx).dataType) THEN
                __ConstEval_SetFloat result, Symbols_Symbols(constIdx).dataType, Symbols_Symbols(constIdx).constFloatValue
            ELSEIF __ConstEval_IsUnsignedType(Symbols_Symbols(constIdx).dataType) THEN
                __ConstEval_SetUnsignedInteger result, Symbols_Symbols(constIdx).dataType, Symbols_Symbols(constIdx).constUIntValue
            ELSE
                __ConstEval_SetSignedInteger result, Symbols_Symbols(constIdx).dataType, Symbols_Symbols(constIdx).constIntValue
            END IF

            DIM explicitType AS LONG: explicitType = Symbols_GetTypeFromSuffix(token.value, SYMBOLS_TYPE_UNKNOWN)
            IF explicitType <> SYMBOLS_TYPE_UNKNOWN THEN
                DIM castValue AS ConstEval_Value
                __ConstEval_CastValue result, explicitType, castValue
                result = castValue
            END IF

            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
            __ConstEval_ParsePrimary = _TRUE
            EXIT FUNCTION
        END IF

        __ConstEval_ErrorMessage = "Unexpected element '" + __ConstEval_FormatToken(__ConstEval_CurrentToken) + "'"
        EXIT FUNCTION
    END IF

    __ConstEval_ErrorMessage = "Unexpected element '" + __ConstEval_FormatToken(__ConstEval_CurrentToken) + "'"
END FUNCTION

FUNCTION __ConstEval_ParseTypeLiteralValue%% (result AS ConstEval_Value)
    DIM startToken AS LONG: startToken = __ConstEval_CurrentToken
    DIM isUnsigned AS _BYTE: isUnsigned = _FALSE
    DIM dataType AS LONG: dataType = SYMBOLS_TYPE_UNKNOWN

    IF __ConstEval_CurrentToken < __ConstEval_StopToken THEN
        IF Lexer_Tokens(__ConstEval_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD _ANDALSO UCASE$(Lexer_Tokens(__ConstEval_CurrentToken).value) = "_UNSIGNED" THEN
            isUnsigned = _TRUE
            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1
        END IF
    END IF

    IF __ConstEval_CurrentToken < __ConstEval_StopToken THEN
        IF Lexer_Tokens(__ConstEval_CurrentToken).tokenType = LEXER_TOKEN_TYPE_KEYWORD THEN
            DIM keywordText AS STRING: keywordText = UCASE$(Lexer_Tokens(__ConstEval_CurrentToken).value)
            __ConstEval_CurrentToken = __ConstEval_CurrentToken + 1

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
    END IF

    IF dataType = SYMBOLS_TYPE_UNKNOWN THEN
        __ConstEval_CurrentToken = startToken
        __ConstEval_ParseTypeLiteralValue = _FALSE
    ELSE
        __ConstEval_SetTypeLiteral result, dataType
        __ConstEval_ParseTypeLiteralValue = _TRUE
    END IF
END FUNCTION

FUNCTION __ConstEval_InvokeFunction%% (funcName AS STRING, argValues() AS ConstEval_Value, argCount AS LONG, result AS ConstEval_Value)
    SELECT CASE funcName
        CASE "_PI"
            IF argCount = 0 THEN
                __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _PI
            ELSEIF argCount = 1 THEN
                __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _PI(__ConstEval_GetNumericAsFloat(argValues(1)))
            ELSE
                __ConstEval_ErrorMessage = "Unexpected element '" + funcName + "'"
                EXIT FUNCTION
            END IF
        CASE "_ACOS"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _ACOS(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_ASIN"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _ASIN(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_ARCSEC"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _ARCSEC(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_ARCCOT"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _ARCCOT(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_ARCCSC"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _ARCCSC(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_SECH"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _SECH(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_CSCH"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _CSCH(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_COTH"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _COTH(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "COS"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, COS(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "SIN"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, SIN(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "TAN"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, TAN(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "LOG"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, LOG(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "EXP"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, EXP(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "ATN"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, ATN(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_D2R"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _D2R(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_D2G"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _D2G(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_R2D"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _R2D(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_R2G"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, (__ConstEval_GetNumericAsFloat(argValues(1)) * _PI) / 200##
        CASE "_G2D"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _G2D(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_G2R"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, (__ConstEval_GetNumericAsFloat(argValues(1)) * 200##) / _PI
        CASE "ABS"
            IF __ConstEval_IsFloatType(argValues(1).dataType) THEN
                __ConstEval_SetFloat result, argValues(1).dataType, ABS(__ConstEval_GetNumericAsFloat(argValues(1)))
            ELSEIF __ConstEval_IsUnsignedType(argValues(1).dataType) THEN
                __ConstEval_SetUnsignedInteger result, argValues(1).dataType, argValues(1).uintValue
            ELSE
                __ConstEval_SetSignedInteger result, argValues(1).dataType, ABS(__ConstEval_GetNumericAsSigned(argValues(1)))
            END IF
        CASE "SGN"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, SGN(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "INT"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, INT(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_ROUND"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _ROUND(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_CEIL"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _CEIL(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "FIX"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, FIX(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "LEN"
            IF argCount <> 1 THEN
                __ConstEval_ErrorMessage = "Unexpected element '" + funcName + "'"
                EXIT FUNCTION
            END IF

            IF argValues(1).isTypeLiteral THEN
                __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, Symbols_GetTypeSizeBytes(argValues(1).dataType)
            ELSEIF argValues(1).dataType = SYMBOLS_TYPE_STRING THEN
                __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, LEN(argValues(1).stringValue)
            ELSE
                __ConstEval_ErrorMessage = "Unexpected element '" + funcName + "'"
                EXIT FUNCTION
            END IF
        CASE "_SEC"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _SEC(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_CSC"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _CSC(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_COT"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, _COT(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "_RGB32"
            SELECT CASE argCount
                CASE 1
                    __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGB32(__ConstEval_GetNumericAsSigned(argValues(1)))
                CASE 2
                    __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGB32(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)))
                CASE 3
                    __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGB32(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)), __ConstEval_GetNumericAsSigned(argValues(3)))
                CASE 4
                    __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGB32(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)), __ConstEval_GetNumericAsSigned(argValues(3)), __ConstEval_GetNumericAsSigned(argValues(4)))
                CASE ELSE
                    __ConstEval_ErrorMessage = "Unexpected element '" + funcName + "'"
                    EXIT FUNCTION
            END SELECT
        CASE "_RGBA32"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGBA32(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)), __ConstEval_GetNumericAsSigned(argValues(3)), __ConstEval_GetNumericAsSigned(argValues(4)))
        CASE "_RGB"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGB(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)), __ConstEval_GetNumericAsSigned(argValues(3)), __ConstEval_GetNumericAsSigned(argValues(4)))
        CASE "_RGBA"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RGBA(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)), __ConstEval_GetNumericAsSigned(argValues(3)), __ConstEval_GetNumericAsSigned(argValues(4)), __ConstEval_GetNumericAsSigned(argValues(5)))
        CASE "_RED32"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RED32(__ConstEval_GetNumericAsSigned(argValues(1)))
        CASE "_GREEN32"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _GREEN32(__ConstEval_GetNumericAsSigned(argValues(1)))
        CASE "_BLUE32"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _BLUE32(__ConstEval_GetNumericAsSigned(argValues(1)))
        CASE "_ALPHA32"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _ALPHA32(__ConstEval_GetNumericAsSigned(argValues(1)))
        CASE "_RED"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _RED(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)))
        CASE "_GREEN"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _GREEN(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)))
        CASE "_BLUE"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _BLUE(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)))
        CASE "_ALPHA"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, _ALPHA(__ConstEval_GetNumericAsSigned(argValues(1)), __ConstEval_GetNumericAsSigned(argValues(2)))
        CASE "SQR"
            __ConstEval_SetFloat result, SYMBOLS_TYPE_FLOAT, SQR(__ConstEval_GetNumericAsFloat(argValues(1)))
        CASE "CHR"
            __ConstEval_SetString result, CHR$(__ConstEval_GetNumericAsSigned(argValues(1)))
        CASE "ASC"
            __ConstEval_SetSignedInteger result, SYMBOLS_TYPE_LONG, ASC(argValues(1).stringValue)
        CASE ELSE
            __ConstEval_ErrorMessage = "Unexpected element '" + funcName + "'"
            EXIT FUNCTION
    END SELECT

    __ConstEval_InvokeFunction = _TRUE
END FUNCTION

FUNCTION ConstEval_Evaluate%% (startToken AS LONG, stopToken AS LONG, scopeName AS STRING, result AS ConstEval_Value, nextToken AS LONG)
    __ConstEval_CurrentToken = startToken
    __ConstEval_StopToken = stopToken
    __ConstEval_ScopeName = scopeName
    __ConstEval_ErrorMessage = ""

    IF NOT __ConstEval_ParseExpression(result) THEN EXIT FUNCTION
    nextToken = __ConstEval_CurrentToken
    ConstEval_Evaluate = _TRUE
END FUNCTION

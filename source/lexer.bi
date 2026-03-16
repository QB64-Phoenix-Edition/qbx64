$INCLUDEONCE

'$INCLUDE:'preprocessor.bi'

' Token types
CONST LEXER_TOKEN_TYPE_UNKNOWN = 0
CONST LEXER_TOKEN_TYPE_KEYWORD = 1
CONST LEXER_TOKEN_TYPE_IDENTIFIER = 2
CONST LEXER_TOKEN_TYPE_STRING_LITERAL = 3
CONST LEXER_TOKEN_TYPE_NUMBER_LITERAL = 4
CONST LEXER_TOKEN_TYPE_OPERATOR = 5
CONST LEXER_TOKEN_TYPE_SYMBOL = 6
CONST LEXER_TOKEN_TYPE_EOL = 7
CONST LEXER_TOKEN_TYPE_EOF = 8

CONST __ASCII_DIGIT_0 = 48
CONST __ASCII_DIGIT_9 = 57
CONST __ASCII_UPPER_A = 65
CONST __ASCII_UPPER_Z = 90
CONST __ASCII_LOWER_A = 97
CONST __ASCII_LOWER_Z = 122

TYPE Lexer_Token
    tokenType AS LONG
    value AS STRING
    fileName AS STRING
    lineNumber AS LONG
END TYPE

REDIM SHARED Lexer_Tokens(0 TO 0) AS Lexer_Token
DIM SHARED Lexer_TokenCount AS LONG

SUB Lexer_Reset
    Lexer_TokenCount = 0
    REDIM Lexer_Tokens(0 TO 1000) AS Lexer_Token
END SUB

SUB Lexer_AddToken (tokenType AS LONG, value AS STRING, fileName AS STRING, lineNumber AS LONG)
    Logger_Trace "Lexed [" + STR$(tokenType) + "]: " + value
    Lexer_TokenCount = Lexer_TokenCount + 1
    IF Lexer_TokenCount > UBOUND(Lexer_Tokens) THEN
        REDIM _PRESERVE Lexer_Tokens(0 TO UBOUND(Lexer_Tokens) + 1000) AS Lexer_Token
    END IF
    Lexer_Tokens(Lexer_TokenCount).tokenType = tokenType
    Lexer_Tokens(Lexer_TokenCount).value = value
    Lexer_Tokens(Lexer_TokenCount).fileName = fileName
    Lexer_Tokens(Lexer_TokenCount).lineNumber = lineNumber
END SUB

'$INCLUDE:'keywords.bi'

FUNCTION __Lexer_IsAlpha%% (c AS LONG)
    __Lexer_IsAlpha = (c >= __ASCII_UPPER_A _ANDALSO c <= __ASCII_UPPER_Z) _ORELSE (c >= __ASCII_LOWER_A _ANDALSO c <= __ASCII_LOWER_Z) _ORELSE c = _ASC_UNDERSCORE
END FUNCTION

FUNCTION __Lexer_IsDigit%% (c AS LONG)
    __Lexer_IsDigit = (c >= __ASCII_DIGIT_0 _ANDALSO c <= __ASCII_DIGIT_9)
END FUNCTION

FUNCTION __Lexer_IsAlphaNumeric%% (c AS LONG)
    __Lexer_IsAlphaNumeric = __Lexer_IsAlpha(c) _ORELSE __Lexer_IsDigit(c)
END FUNCTION

SUB Lexer_Process
    Lexer_Reset

    DIM i AS LONG
    FOR i = 1 TO Preprocessor_LineCount
        DIM lineContent AS STRING: lineContent = Preprocessor_Lines(i).content
        DIM fileName AS STRING: fileName = Preprocessor_Lines(i).fileName
        DIM lineNumber AS LONG: lineNumber = Preprocessor_Lines(i).lineNumber

        DIM j AS LONG: j = 1
        DIM n AS LONG: n = LEN(lineContent)

        WHILE j <= n
            DIM c AS LONG: c = ASC(lineContent, j)
            
            IF c = _ASC_SPACE _ORELSE c = _ASC_HT THEN ' Skip whitespace
                j = j + 1
            ELSEIF c = _ASC_APOSTROPHE THEN ' Comment (ignore rest of line)
                j = n + 1
            ELSEIF c = _ASC_QUOTE THEN ' String literal
                DIM s AS STRING: s = ""
                j = j + 1
                WHILE j <= n
                    DIM c2 AS LONG: c2 = ASC(lineContent, j)
                    IF c2 = _ASC_QUOTE THEN
                        ' Check for doubled quotes (QB64 way to escape)
                        IF j < n _ANDALSO ASC(lineContent, j + 1) = _ASC_QUOTE THEN
                            s = s + _CHR_QUOTE
                            j = j + 2
                        ELSE
                            j = j + 1
                            EXIT WHILE
                        END IF
                    ELSE
                        s = s + CHR$(c2)
                        j = j + 1
                    END IF
                WEND
                Lexer_AddToken LEXER_TOKEN_TYPE_STRING_LITERAL, s, fileName, lineNumber
            ELSEIF __Lexer_IsDigit(c) _ORELSE (c = _ASC_FULLSTOP _ANDALSO j < n _ANDALSO __Lexer_IsDigit(ASC(lineContent, j + 1))) _ORELSE (c = _ASC_AMPERSAND _ANDALSO j < n _ANDALSO (UCASE$(MID$(lineContent, j + 1, 1)) = "H" _ORELSE UCASE$(MID$(lineContent, j + 1, 1)) = "B" _ORELSE UCASE$(MID$(lineContent, j + 1, 1)) = "O")) THEN
                ' Number literal
                DIM start AS LONG: start = j
                
                IF c = _ASC_AMPERSAND THEN ' &H, &B, &O
                    j = j + 2
                    WHILE j <= n
                        c = ASC(lineContent, j)
                        DIM cu AS STRING: cu = UCASE$(CHR$(c))
                        ' Hex, Bin, Oct digits
                        IF __Lexer_IsDigit(c) _ORELSE (cu >= "A" _ANDALSO cu <= "F") _ORELSE c = _ASC_AMPERSAND _ORELSE c = _ASC_PERCENT _ORELSE c = _ASC_TILDE THEN
                            j = j + 1
                        ELSE
                            EXIT WHILE
                        END IF
                    WEND
                ELSE
                    DIM seenExponent AS _BYTE: seenExponent = _FALSE
                    WHILE j <= n
                        c = ASC(lineContent, j)
                        DIM upperC AS STRING: upperC = UCASE$(CHR$(c))
                        IF __Lexer_IsDigit(c) _ORELSE c = _ASC_FULLSTOP _ORELSE c = _ASC_AMPERSAND _ORELSE c = _ASC_PERCENT _ORELSE c = _ASC_HASH _ORELSE c = _ASC_EXCLAMATION _ORELSE c = _ASC_TILDE _ORELSE c = _ASC_GRAVE THEN
                            j = j + 1
                        ELSEIF (upperC = "E" _ORELSE upperC = "D" _ORELSE upperC = "F") _ANDALSO seenExponent = _FALSE THEN
                            seenExponent = _TRUE
                            j = j + 1
                            IF j <= n THEN
                                DIM signC AS LONG: signC = ASC(lineContent, j)
                                IF signC = _ASC_PLUS _ORELSE signC = _ASC_MINUS THEN
                                    j = j + 1
                                END IF
                            END IF
                        ELSE
                            EXIT WHILE
                        END IF
                    WEND
                END IF
                
                DIM numVal AS STRING: numVal = MID$(lineContent, start, j - start)
                Logger_Trace "Lexed number: " + numVal
                Lexer_AddToken LEXER_TOKEN_TYPE_NUMBER_LITERAL, numVal, fileName, lineNumber
            ELSEIF __Lexer_IsAlpha(c) THEN
                ' Identifier or Keyword
                DIM startId AS LONG: startId = j
                j = j + 1
                WHILE j <= n
                    c = ASC(lineContent, j)
                    IF __Lexer_IsAlphaNumeric(c) THEN
                        j = j + 1
                    ELSE
                        EXIT WHILE
                    END IF
                WEND
                ' Check for type suffix
                IF j <= n THEN
                    IF j <= n - 2 THEN
                        DIM suffix3 AS STRING: suffix3 = UCASE$(MID$(lineContent, j, 3))
                        IF suffix3 = "~%%" _ORELSE suffix3 = "~&&" _ORELSE suffix3 = "~%&" THEN
                            j = j + 3
                        END IF
                    END IF

                    IF j <= n THEN
                        IF j <= n - 1 THEN
                            DIM suffix2 AS STRING: suffix2 = UCASE$(MID$(lineContent, j, 2))
                            IF suffix2 = "%%" _ORELSE suffix2 = "&&" _ORELSE suffix2 = "##" _ORELSE suffix2 = "~%" _ORELSE suffix2 = "~&" _ORELSE suffix2 = "%&" _ORELSE suffix2 = "~`" THEN
                                j = j + 2
                            END IF
                        END IF
                    END IF

                    IF j <= n THEN
                        c = ASC(lineContent, j)
                        IF INSTR("$%&!#`", CHR$(c)) > 0 THEN
                            j = j + 1
                        END IF
                    END IF
                END IF
                
                DIM id AS STRING: id = MID$(lineContent, startId, j - startId)
                IF Keywords_IsKeyword(id) THEN
                    Lexer_AddToken LEXER_TOKEN_TYPE_KEYWORD, id, fileName, lineNumber
                ELSE
                    Lexer_AddToken LEXER_TOKEN_TYPE_IDENTIFIER, id, fileName, lineNumber
                END IF
            ELSE
                ' Operators and Symbols
                DIM op AS STRING: op = CHR$(c)
                ' Check for multi-character operators
                IF j < n THEN
                    DIM nextC AS LONG: nextC = ASC(lineContent, j + 1)
                    IF (c = _ASC_LESSTHAN _ANDALSO nextC = _ASC_GREATERTHAN) _ORELSE (c = _ASC_GREATERTHAN _ANDALSO nextC = _ASC_LESSTHAN) _ORELSE (c = _ASC_LESSTHAN _ANDALSO nextC = _ASC_EQUAL) _ORELSE (c = _ASC_GREATERTHAN _ANDALSO nextC = _ASC_EQUAL) _ORELSE (c = _ASC_EQUAL _ANDALSO nextC = _ASC_LESSTHAN) _ORELSE (c = _ASC_EQUAL _ANDALSO nextC = _ASC_GREATERTHAN) THEN ' <>, ><, <=, >=, =<, =>
                        op = op + CHR$(nextC)
                        j = j + 1
                    END IF
                END IF
                
                IF INSTR("+-*/\^=<>", CHR$(c)) > 0 THEN
                    Lexer_AddToken LEXER_TOKEN_TYPE_OPERATOR, op, fileName, lineNumber
                ELSE
                    Lexer_AddToken LEXER_TOKEN_TYPE_SYMBOL, op, fileName, lineNumber
                END IF
                j = j + 1
            END IF
        WEND
        Lexer_AddToken LEXER_TOKEN_TYPE_EOL, "", fileName, lineNumber
    NEXT
    Lexer_AddToken LEXER_TOKEN_TYPE_EOF, "", "", 0
END SUB

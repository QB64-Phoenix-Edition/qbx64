$INCLUDEONCE

'$INCLUDE:'symbols.bi'
'$INCLUDE:'parser.bi'

DIM SHARED CodegenCpp_GeneratedFile AS STRING

FUNCTION __CodegenCpp_GetRandomName$ ()
    STATIC seeded AS _BYTE
    IF seeded = _FALSE THEN
        RANDOMIZE TIMER
        seeded = _TRUE
    END IF
    DIM result AS STRING
    DIM i AS LONG
    FOR i = 1 TO 12
        DIM c AS LONG: c = INT(RND * 62)
        IF c < 10 THEN
            result = result + CHR$(48 + c)
        ELSEIF c < 36 THEN
            result = result + CHR$(65 + c - 10)
        ELSE
            result = result + CHR$(97 + c - 36)
        END IF
    NEXT
    __CodegenCpp_GetRandomName = result
END FUNCTION

DIM SHARED __CodegenCpp_LocalDeclCount AS LONG
REDIM SHARED __CodegenCpp_LocalDeclNames(0 TO 0) AS STRING
REDIM SHARED __CodegenCpp_LoopExitKinds(0 TO 0) AS STRING
REDIM SHARED __CodegenCpp_LoopExitLabels(0 TO 0) AS STRING
DIM SHARED __CodegenCpp_LoopExitDepth AS LONG
DIM SHARED __CodegenCpp_LoopExitLabelCount AS LONG
REDIM SHARED __CodegenCpp_GosubIds(0 TO 0) AS LONG
DIM SHARED __CodegenCpp_GosubCount AS LONG

DIM SHARED __CodegenCpp_ErrorHandlerCount AS LONG
REDIM SHARED __CodegenCpp_ErrorHandlerIds(0 TO 0) AS LONG
REDIM SHARED __CodegenCpp_ErrorHandlerLabelNames(0 TO 0) AS STRING

' DATA/READ/RESTORE codegen state
DIM SHARED __CodegenCpp_DataByteCount AS LONG
REDIM SHARED __CodegenCpp_DataBytes(0 TO 0) AS LONG
DIM SHARED __CodegenCpp_DataRestoreLabelCount AS LONG
REDIM SHARED __CodegenCpp_DataRestoreLabelNames(0 TO 0) AS STRING
REDIM SHARED __CodegenCpp_DataRestoreLabelOffsets(0 TO 0) AS LONG

CONST __CODEGENCPP_INPUTFLAG_ISSTRING = 1073741824
CONST __CODEGENCPP_INPUTFLAG_ISFLOAT = 536870912
CONST __CODEGENCPP_INPUTFLAG_ISUNSIGNED = 268435456
CONST __CODEGENCPP_INPUTFLAG_LINEINPUT = 512

CONST __CODEGENCPP_ASCII_COMMA = 44
CONST __CODEGENCPP_ASCII_NUL = 0

FUNCTION __CodegenCpp_GetCType$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_LONG: __CodegenCpp_GetCType = "qbx64::Int32"
        CASE SYMBOLS_TYPE_STRING: __CodegenCpp_GetCType = "qbx64::qbs *"
        CASE SYMBOLS_TYPE_BYTE: __CodegenCpp_GetCType = "qbx64::Int8"
        CASE SYMBOLS_TYPE_INTEGER: __CodegenCpp_GetCType = "qbx64::Int16"
        CASE SYMBOLS_TYPE_INTEGER64: __CodegenCpp_GetCType = "qbx64::Int64"
        CASE SYMBOLS_TYPE_SINGLE: __CodegenCpp_GetCType = "float"
        CASE SYMBOLS_TYPE_DOUBLE: __CodegenCpp_GetCType = "double"
        CASE SYMBOLS_TYPE_FLOAT: __CodegenCpp_GetCType = "long double"
        CASE SYMBOLS_TYPE_UBYTE: __CodegenCpp_GetCType = "qbx64::UInt8"
        CASE SYMBOLS_TYPE_UINTEGER: __CodegenCpp_GetCType = "qbx64::UInt16"
        CASE SYMBOLS_TYPE_ULONG: __CodegenCpp_GetCType = "qbx64::UInt32"
        CASE SYMBOLS_TYPE_UINTEGER64: __CodegenCpp_GetCType = "qbx64::UInt64"
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetCType = "qbx64::Offset"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetCType = "qbx64::UOffset"
        CASE SYMBOLS_TYPE_MEM: __CodegenCpp_GetCType = "qbx64::mem_block"
        CASE SYMBOLS_TYPE_BIT: __CodegenCpp_GetCType = "qbx64::Int64"
        CASE SYMBOLS_TYPE_UBIT: __CodegenCpp_GetCType = "qbx64::UInt64"
        CASE SYMBOLS_TYPE_UDT: __CodegenCpp_GetCType = "void *" ' Placeholder
        CASE ELSE: __CodegenCpp_GetCType = "qbx64::Int32"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetStorageCType$ (dataType AS LONG)
    IF dataType = SYMBOLS_TYPE_FLOAT THEN
        __CodegenCpp_GetStorageCType = "long double"
    ELSE
        __CodegenCpp_GetStorageCType = __CodegenCpp_GetCType(dataType)
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetNormalizedBitLength& (bitLength AS LONG)
    DIM normalizedBitLength AS LONG: normalizedBitLength = bitLength
    IF normalizedBitLength <= 0 THEN normalizedBitLength = 1
    __CodegenCpp_GetNormalizedBitLength = normalizedBitLength
END FUNCTION

FUNCTION __CodegenCpp_GetBitScalarCType$ (dataType AS LONG, bitLength AS LONG)
    DIM normalizedBitLength AS LONG: normalizedBitLength = __CodegenCpp_GetNormalizedBitLength(bitLength)
    IF normalizedBitLength <= 32 THEN
        __CodegenCpp_GetBitScalarCType = _IIF(dataType = SYMBOLS_TYPE_UBIT, "qbx64::UInt32", "qbx64::Int32")
    ELSE
        __CodegenCpp_GetBitScalarCType = _IIF(dataType = SYMBOLS_TYPE_UBIT, "qbx64::UInt64", "qbx64::Int64")
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetStorageCTypeEx$ (dataType AS LONG, bitLength AS LONG, useBitArrayStorage AS _BYTE)
    IF dataType = SYMBOLS_TYPE_FLOAT THEN
        __CodegenCpp_GetStorageCTypeEx = "long double"
    ELSEIF Symbols_IsBitType(dataType) THEN
        IF useBitArrayStorage THEN
            __CodegenCpp_GetStorageCTypeEx = "qbx64::UInt8"
        ELSE
            __CodegenCpp_GetStorageCTypeEx = __CodegenCpp_GetBitScalarCType(dataType, bitLength)
        END IF
    ELSE
        __CodegenCpp_GetStorageCTypeEx = __CodegenCpp_GetCType(dataType)
    END IF
END FUNCTION

FUNCTION __CodegenCpp_IsBitArraySym%% (symIdx AS LONG)
    IF symIdx <> 0 _ANDALSO Symbols_IsBitType(Symbols_Symbols(symIdx).dataType) THEN
        __CodegenCpp_IsBitArraySym = Symbols_Symbols(symIdx).isArray _ORELSE Symbols_Symbols(symIdx).isArrayParameter
    ELSE
        __CodegenCpp_IsBitArraySym = _FALSE
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetSymbolStorageCType$ (symIdx AS LONG)
    IF symIdx = 0 THEN
        __CodegenCpp_GetSymbolStorageCType = __CodegenCpp_GetStorageCType(SYMBOLS_TYPE_LONG)
        EXIT FUNCTION
    END IF

    __CodegenCpp_GetSymbolStorageCType = __CodegenCpp_GetStorageCTypeEx(Symbols_Symbols(symIdx).dataType, Symbols_Symbols(symIdx).bitLength, __CodegenCpp_IsBitArraySym(symIdx))
END FUNCTION

FUNCTION __CodegenCpp_GetNodeValueCType$ (nodeIdx AS LONG)
    DIM nodeType AS LONG: nodeType = __CodegenCpp_GetNodeType(nodeIdx)
    __CodegenCpp_GetNodeValueCType = __CodegenCpp_GetStorageCTypeEx(nodeType, __CodegenCpp_GetBitLength(nodeIdx), _FALSE)
END FUNCTION

FUNCTION __CodegenCpp_IsBitArrayElem%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __CodegenCpp_IsBitArrayElem = _FALSE
        EXIT FUNCTION
    END IF

    IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS _ANDALSO Parser_Nodes(nodeIdx).firstChild <> 0 THEN
        DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
        __CodegenCpp_IsBitArrayElem = __CodegenCpp_IsBitArraySym(symIdx)
    ELSE
        __CodegenCpp_IsBitArrayElem = _FALSE
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetCPrefix$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_LONG: __CodegenCpp_GetCPrefix = "l"
        CASE SYMBOLS_TYPE_STRING: __CodegenCpp_GetCPrefix = "s"
        CASE SYMBOLS_TYPE_BYTE: __CodegenCpp_GetCPrefix = "b"
        CASE SYMBOLS_TYPE_INTEGER: __CodegenCpp_GetCPrefix = "i"
        CASE SYMBOLS_TYPE_INTEGER64: __CodegenCpp_GetCPrefix = "q"
        CASE SYMBOLS_TYPE_SINGLE: __CodegenCpp_GetCPrefix = "f"
        CASE SYMBOLS_TYPE_DOUBLE: __CodegenCpp_GetCPrefix = "d"
        CASE SYMBOLS_TYPE_FLOAT: __CodegenCpp_GetCPrefix = "x"
        CASE SYMBOLS_TYPE_UBYTE: __CodegenCpp_GetCPrefix = "ub"
        CASE SYMBOLS_TYPE_UINTEGER: __CodegenCpp_GetCPrefix = "ui"
        CASE SYMBOLS_TYPE_ULONG: __CodegenCpp_GetCPrefix = "ul"
        CASE SYMBOLS_TYPE_UINTEGER64: __CodegenCpp_GetCPrefix = "uq"
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetCPrefix = "o"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetCPrefix = "uo"
        CASE SYMBOLS_TYPE_MEM: __CodegenCpp_GetCPrefix = "m"
        CASE SYMBOLS_TYPE_BIT: __CodegenCpp_GetCPrefix = "bit"
        CASE SYMBOLS_TYPE_UBIT: __CodegenCpp_GetCPrefix = "ubit"
        CASE SYMBOLS_TYPE_UDT: __CodegenCpp_GetCPrefix = "u"
        CASE ELSE: __CodegenCpp_GetCPrefix = "l"
    END SELECT
END FUNCTION

SUB __CodegenCpp_ResetGosubState
    __CodegenCpp_GosubCount = 0
    REDIM __CodegenCpp_GosubIds(0 TO 16) AS LONG
END SUB

SUB __CodegenCpp_ResetErrorHandlerState
    __CodegenCpp_ErrorHandlerCount = 0
    REDIM __CodegenCpp_ErrorHandlerIds(0 TO 16) AS LONG
    REDIM __CodegenCpp_ErrorHandlerLabelNames(0 TO 16) AS STRING
END SUB

SUB __CodegenCpp_ResetDataState
    __CodegenCpp_DataByteCount = 0
    REDIM __CodegenCpp_DataBytes(0 TO 256) AS LONG

    __CodegenCpp_DataRestoreLabelCount = 0
    REDIM __CodegenCpp_DataRestoreLabelNames(0 TO 32) AS STRING
    REDIM __CodegenCpp_DataRestoreLabelOffsets(0 TO 32) AS LONG
END SUB

SUB __CodegenCpp_DataAppendByte (byteValue AS LONG)
    __CodegenCpp_DataByteCount = __CodegenCpp_DataByteCount + 1
    IF __CodegenCpp_DataByteCount > UBOUND(__CodegenCpp_DataBytes) THEN
        REDIM _PRESERVE __CodegenCpp_DataBytes(0 TO UBOUND(__CodegenCpp_DataBytes) + 1024) AS LONG
    END IF
    __CodegenCpp_DataBytes(__CodegenCpp_DataByteCount) = byteValue AND 255
END SUB

SUB __CodegenCpp_DataAppendText (value AS STRING)
    DIM i AS LONG
    FOR i = 1 TO LEN(value)
        __CodegenCpp_DataAppendByte ASC(value, i)
    NEXT
END SUB

FUNCTION __CodegenCpp_GetDataAtLabelVar$ (labelName AS STRING)
    __CodegenCpp_GetDataAtLabelVar = "data_at_LABEL_" + labelName
END FUNCTION

FUNCTION __CodegenCpp_FindDataRestoreLabelIdx& (labelName AS STRING)
    DIM i AS LONG
    FOR i = 1 TO __CodegenCpp_DataRestoreLabelCount
        IF __CodegenCpp_DataRestoreLabelNames(i) = labelName THEN
            __CodegenCpp_FindDataRestoreLabelIdx = i
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB __CodegenCpp_AddDataRestoreLabel (labelName AS STRING)
    IF LEN(labelName) = 0 THEN EXIT SUB
    IF __CodegenCpp_FindDataRestoreLabelIdx(labelName) <> 0 THEN EXIT SUB

    __CodegenCpp_DataRestoreLabelCount = __CodegenCpp_DataRestoreLabelCount + 1
    IF __CodegenCpp_DataRestoreLabelCount > UBOUND(__CodegenCpp_DataRestoreLabelNames) THEN
        REDIM _PRESERVE __CodegenCpp_DataRestoreLabelNames(0 TO UBOUND(__CodegenCpp_DataRestoreLabelNames) + 32) AS STRING
        REDIM _PRESERVE __CodegenCpp_DataRestoreLabelOffsets(0 TO UBOUND(__CodegenCpp_DataRestoreLabelOffsets) + 32) AS LONG
    END IF

    __CodegenCpp_DataRestoreLabelNames(__CodegenCpp_DataRestoreLabelCount) = labelName
    __CodegenCpp_DataRestoreLabelOffsets(__CodegenCpp_DataRestoreLabelCount) = 0
END SUB

SUB __CodegenCpp_CollectDataOffsets (nodeIdx AS LONG, dataOffset AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)

    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_DATA
            DIM fieldIdx AS LONG: fieldIdx = node.firstChild
            WHILE fieldIdx <> 0
                DIM fieldText AS STRING: fieldText = Parser_Nodes(fieldIdx).value
                __CodegenCpp_DataAppendText fieldText
                __CodegenCpp_DataAppendByte __CODEGENCPP_ASCII_COMMA
                dataOffset = dataOffset + LEN(fieldText) + 1
                fieldIdx = Parser_Nodes(fieldIdx).nextSibling
            WEND
            EXIT SUB

        CASE PARSER_NODE_TYPE_LABEL
            DIM labelIdx AS LONG: labelIdx = __CodegenCpp_FindDataRestoreLabelIdx(node.value)
            IF labelIdx <> 0 THEN
                __CodegenCpp_DataRestoreLabelOffsets(labelIdx) = dataOffset
            END IF
    END SELECT

    DIM child AS LONG: child = node.firstChild
    WHILE child <> 0
        __CodegenCpp_CollectDataOffsets child, dataOffset
        child = Parser_Nodes(child).nextSibling
    WEND
END SUB

SUB __CodegenCpp_BuildDataTables (rootIdx AS LONG)
    __CodegenCpp_ResetDataState

    DIM i AS LONG
    FOR i = 1 TO __Parser_DataLabelRefCount
        __CodegenCpp_AddDataRestoreLabel __Parser_DataLabelRefNames(i)
    NEXT

    DIM dataOffset AS LONG
    __CodegenCpp_CollectDataOffsets rootIdx, dataOffset
END SUB

SUB __CodegenCpp_WriteDataInitializers (f AS LONG)
    DIM j AS LONG
    FOR j = 1 TO __CodegenCpp_DataRestoreLabelCount
        PRINT #f, "static const qbx64::Offset " + __CodegenCpp_GetDataAtLabelVar(__CodegenCpp_DataRestoreLabelNames(j)) + " = " + _TRIM$(STR$(__CodegenCpp_DataRestoreLabelOffsets(j))) + ";"
    NEXT
END SUB

FUNCTION __CodegenCpp_IsDigitString%% (s AS STRING)
    IF LEN(s) = 0 THEN
        __CodegenCpp_IsDigitString = _FALSE
        EXIT FUNCTION
    END IF

    DIM i AS LONG
    FOR i = 1 TO LEN(s)
        DIM ch AS LONG: ch = ASC(MID$(s, i, 1))
        IF ch < 48 _ORELSE ch > 57 THEN
            __CodegenCpp_IsDigitString = _FALSE
            EXIT FUNCTION
        END IF
    NEXT

    __CodegenCpp_IsDigitString = _TRUE
END FUNCTION

SUB __CodegenCpp_AssignErrorHandlerIds (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    IF node.nodeType = PARSER_NODE_TYPE_CALL _ANDALSO UCASE$(node.value) = CALLNAME_ON_ERROR THEN
        DIM raw AS STRING: raw = node.rawValue
        DIM sep1 AS LONG: sep1 = INSTR(raw, "|")
        DIM mode AS STRING
        DIM labelName AS STRING
        IF sep1 > 0 THEN
            mode = LEFT$(raw, sep1 - 1)
            labelName = MID$(raw, sep1 + 1)
        ELSE
            mode = raw
        END IF

        IF mode = "SET" _ORELSE mode = "NEW" THEN
            __CodegenCpp_ErrorHandlerCount = __CodegenCpp_ErrorHandlerCount + 1
            DIM handlerId AS LONG: handlerId = __CodegenCpp_ErrorHandlerCount

            IF handlerId > UBOUND(__CodegenCpp_ErrorHandlerIds) THEN
                REDIM _PRESERVE __CodegenCpp_ErrorHandlerIds(0 TO UBOUND(__CodegenCpp_ErrorHandlerIds) + 16) AS LONG
                REDIM _PRESERVE __CodegenCpp_ErrorHandlerLabelNames(0 TO UBOUND(__CodegenCpp_ErrorHandlerLabelNames) + 16) AS STRING
            END IF

            __CodegenCpp_ErrorHandlerIds(handlerId) = handlerId
            __CodegenCpp_ErrorHandlerLabelNames(handlerId) = labelName

            Parser_Nodes(nodeIdx).rawValue = mode + "|" + labelName + "|" + _TRIM$(STR$(handlerId))
        END IF
    END IF

    DIM child AS LONG: child = node.firstChild
    WHILE child <> 0
        __CodegenCpp_AssignErrorHandlerIds child
        child = Parser_Nodes(child).nextSibling
    WEND
END SUB

SUB __CodegenCpp_AddGosubId (gosubId AS LONG)
    DIM i AS LONG
    IF gosubId <= 0 THEN EXIT SUB

    FOR i = 1 TO __CodegenCpp_GosubCount
        IF __CodegenCpp_GosubIds(i) = gosubId THEN EXIT SUB
    NEXT

    __CodegenCpp_GosubCount = __CodegenCpp_GosubCount + 1
    IF __CodegenCpp_GosubCount > UBOUND(__CodegenCpp_GosubIds) THEN
        REDIM _PRESERVE __CodegenCpp_GosubIds(0 TO UBOUND(__CodegenCpp_GosubIds) + 16) AS LONG
    END IF
    __CodegenCpp_GosubIds(__CodegenCpp_GosubCount) = gosubId
END SUB

SUB __CodegenCpp_CollectGosubIds (nodeIdx AS LONG, walkIntoProcedures AS _BYTE)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    IF node.nodeType = PARSER_NODE_TYPE_GOSUB THEN
        __CodegenCpp_AddGosubId VAL(node.rawValue)
    END IF

    IF (node.nodeType = PARSER_NODE_TYPE_FUNCTION _ORELSE node.nodeType = PARSER_NODE_TYPE_SUB) _ANDALSO NOT walkIntoProcedures THEN
        EXIT SUB
    END IF

    DIM child AS LONG: child = node.firstChild
    WHILE child <> 0
        __CodegenCpp_CollectGosubIds child, walkIntoProcedures
        child = Parser_Nodes(child).nextSibling
    WEND
END SUB

FUNCTION __CodegenCpp_GetLabelCName$ (labelName AS STRING)
    __CodegenCpp_GetLabelCName = "__qb64pe_label_" + labelName
END FUNCTION

FUNCTION __CodegenCpp_GetGosubReturnLabel$ (gosubId AS LONG)
    __CodegenCpp_GetGosubReturnLabel = "__qb64pe_gosub_return_" + _TRIM$(STR$(gosubId))
END FUNCTION

FUNCTION __CodegenCpp_GetInputTypeFlags$ (dataType AS LONG)
    DIM typeFlags AS LONG: typeFlags = Symbols_GetTypeSizeBits(dataType)

    IF Symbols_IsFloatType(dataType) THEN
        typeFlags = typeFlags + __CODEGENCPP_INPUTFLAG_ISFLOAT
    END IF
    IF Symbols_IsUnsignedType(dataType) THEN
        typeFlags = typeFlags + __CODEGENCPP_INPUTFLAG_ISUNSIGNED
    END IF

    __CodegenCpp_GetInputTypeFlags = _TRIM$(STR$(typeFlags))
END FUNCTION

FUNCTION __CodegenCpp_FormatNumberLiteral$ (literalValue AS STRING)
    DIM suffixValue AS STRING: suffixValue = UCASE$(Symbols_GetSuffix(literalValue))
    DIM normalizedValue AS STRING: normalizedValue = literalValue
    IF LEN(suffixValue) > 0 THEN
        normalizedValue = LEFT$(literalValue, LEN(literalValue) - LEN(suffixValue))
    END IF

    DIM upperBase AS STRING: upperBase = UCASE$(normalizedValue)
    DIM isBaseLiteral AS _BYTE
    IF LEFT$(upperBase, 2) = "&H" THEN
        normalizedValue = "0x" + MID$(upperBase, 3)
        isBaseLiteral = _TRUE
    ELSEIF LEFT$(upperBase, 2) = "&B" THEN
        normalizedValue = "0b" + MID$(upperBase, 3)
        isBaseLiteral = _TRUE
    ELSEIF LEFT$(upperBase, 2) = "&O" THEN
        normalizedValue = "0" + MID$(upperBase, 3)
        isBaseLiteral = _TRUE
    ELSE
        DIM i AS LONG
        FOR i = 1 TO LEN(normalizedValue)
            DIM c AS STRING: c = MID$(normalizedValue, i, 1)
            IF UCASE$(c) = "D" _ORELSE UCASE$(c) = "F" THEN MID$(normalizedValue, i, 1) = "e"
        NEXT

        upperBase = UCASE$(normalizedValue)
        IF RIGHT$(upperBase, 2) = "E+" _ORELSE RIGHT$(upperBase, 2) = "E-" THEN
            normalizedValue = normalizedValue + "0"
        ELSEIF RIGHT$(upperBase, 1) = "E" THEN
            normalizedValue = normalizedValue + "0"
        END IF
    END IF

    upperBase = UCASE$(normalizedValue)

    SELECT CASE suffixValue
        CASE "!"
            __CodegenCpp_FormatNumberLiteral = normalizedValue + "f"
        CASE "##"
            __CodegenCpp_FormatNumberLiteral = normalizedValue + "l"
        CASE "#", "%", "&", "%%", "&&", "~%%", "~%", "~&", "~&&", "%&", "~%&"
            __CodegenCpp_FormatNumberLiteral = normalizedValue
        CASE ELSE
            IF isBaseLiteral THEN
                __CodegenCpp_FormatNumberLiteral = normalizedValue
            ELSEIF INSTR(upperBase, "F") > 0 THEN
                __CodegenCpp_FormatNumberLiteral = normalizedValue + "l"
            ELSE
                __CodegenCpp_FormatNumberLiteral = normalizedValue
            END IF
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_EscapeString$ (value AS STRING)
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
    __CodegenCpp_EscapeString = result
END FUNCTION

FUNCTION __CodegenCpp_NormalizeConstFloatText$ (text AS STRING, suffixValue AS STRING)
    DIM i AS LONG
    FOR i = 1 TO LEN(text)
        DIM c AS STRING: c = MID$(text, i, 1)
        IF UCASE$(c) = "D" _ORELSE UCASE$(c) = "F" THEN MID$(text, i, 1) = "E"
    NEXT

    DIM upperText AS STRING: upperText = UCASE$(text)
    IF INSTR(text, ".") = 0 _ANDALSO INSTR(upperText, "E") = 0 THEN text = text + ".0"

    __CodegenCpp_NormalizeConstFloatText = text + suffixValue
END FUNCTION

FUNCTION __CodegenCpp_FormatConstFloat$ (value AS _FLOAT, dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_SINGLE
            DIM tSingle AS SINGLE: tSingle = value
            __CodegenCpp_FormatConstFloat = __CodegenCpp_NormalizeConstFloatText(_TRIM$(STR$(tSingle)), "")
        CASE SYMBOLS_TYPE_DOUBLE
            DIM tDouble AS DOUBLE: tDouble = value
            __CodegenCpp_FormatConstFloat = __CodegenCpp_NormalizeConstFloatText(_TRIM$(STR$(tDouble)), "")
        CASE ELSE
            DIM tFloat AS _FLOAT: tFloat = value
            __CodegenCpp_FormatConstFloat = __CodegenCpp_NormalizeConstFloatText(_TRIM$(STR$(tFloat)), "l")
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetHexChars%% (nodeIdx AS LONG)
    DIM dataType AS LONG: dataType = __CodegenCpp_GetNodeType(nodeIdx)

    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BYTE, SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_INTEGER, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_LONG, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_OFFSET, SYMBOLS_TYPE_UOFFSET
            __CodegenCpp_GetHexChars = Symbols_GetTypeSizeBytes(dataType) * 2
        CASE SYMBOLS_TYPE_INTEGER64, SYMBOLS_TYPE_UINTEGER64
            DIM symIdx AS LONG
            IF nodeIdx <> 0 THEN
                IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_IDENTIFIER THEN
                    symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
                END IF
            END IF

            IF symIdx <> 0 THEN
                IF Symbols_Symbols(symIdx).isConstant THEN
                    __CodegenCpp_GetHexChars = 0
                ELSE
                    __CodegenCpp_GetHexChars = Symbols_GetTypeSizeBytes(dataType) * 2
                END IF
            ELSE
                __CodegenCpp_GetHexChars = 0
            END IF
        CASE ELSE
            __CodegenCpp_GetHexChars = Symbols_GetTypeSizeBytes(SYMBOLS_TYPE_LONG) * 2
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetBinOctBits%% (nodeIdx AS LONG)
    DIM dataType AS LONG: dataType = __CodegenCpp_GetNodeType(nodeIdx)

    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BIT, SYMBOLS_TYPE_UBIT
            DIM bitLength AS LONG: bitLength = __CodegenCpp_GetBitLength(nodeIdx)
            IF bitLength > 0 THEN
                __CodegenCpp_GetBinOctBits = bitLength
            ELSE
                __CodegenCpp_GetBinOctBits = Symbols_GetTypeSizeBits(dataType)
            END IF
        CASE ELSE
            __CodegenCpp_GetBinOctBits = Symbols_GetTypeSizeBits(dataType)
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetTypeLiteralNodeType%% (nodeIdx AS LONG)
    IF nodeIdx <> 0 THEN
        IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_TYPE_LITERAL THEN
            __CodegenCpp_GetTypeLiteralNodeType = VAL(Parser_Nodes(nodeIdx).value)
            EXIT FUNCTION
        END IF
    END IF

    __CodegenCpp_GetTypeLiteralNodeType = SYMBOLS_TYPE_UNKNOWN
END FUNCTION

FUNCTION __CodegenCpp_GetTypeSizeExpr$ (dataType AS LONG)
    DIM typeSize AS LONG: typeSize = Symbols_GetTypeSizeBytes(dataType)
    IF typeSize > 0 THEN
        __CodegenCpp_GetTypeSizeExpr = _TRIM$(STR$(typeSize))
    ELSEIF dataType = SYMBOLS_TYPE_MEM THEN
        __CodegenCpp_GetTypeSizeExpr = "sizeof(mem_block)"
    ELSE
        __CodegenCpp_GetTypeSizeExpr = ""
    END IF
END FUNCTION

FUNCTION __CodegenCpp_TryEvalConstInt64%% (nodeIdx AS LONG, value AS _INTEGER64)
    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_NUMBER_LITERAL
            value = VAL(node.value)
            __CodegenCpp_TryEvalConstInt64 = _TRUE

        CASE PARSER_NODE_TYPE_IDENTIFIER
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 _ANDALSO Symbols_Symbols(symIdx).isConstant THEN
                IF Symbols_IsUnsignedType(Symbols_Symbols(symIdx).dataType) THEN
                    value = Symbols_Symbols(symIdx).constUIntValue
                ELSEIF Symbols_IsFloatType(Symbols_Symbols(symIdx).dataType) THEN
                    value = Symbols_Symbols(symIdx).constFloatValue
                ELSE
                    value = Symbols_Symbols(symIdx).constIntValue
                END IF
                __CodegenCpp_TryEvalConstInt64 = _TRUE
            END IF

        CASE PARSER_NODE_TYPE_UNARY_OP
            DIM unaryValue AS _INTEGER64
            IF __CodegenCpp_TryEvalConstInt64(node.firstChild, unaryValue) THEN
                SELECT CASE node.value
                    CASE "+"
                        value = unaryValue
                        __CodegenCpp_TryEvalConstInt64 = _TRUE
                    CASE "-"
                        value = -unaryValue
                        __CodegenCpp_TryEvalConstInt64 = _TRUE
                END SELECT
            END IF

        CASE PARSER_NODE_TYPE_BINARY_OP
            DIM leftValue AS _INTEGER64
            DIM rightValue AS _INTEGER64
            IF __CodegenCpp_TryEvalConstInt64(node.firstChild, leftValue) THEN
                DIM rightNode AS LONG: rightNode = Parser_Nodes(node.firstChild).nextSibling
                IF __CodegenCpp_TryEvalConstInt64(rightNode, rightValue) THEN
                    SELECT CASE node.value
                        CASE "+"
                            value = leftValue + rightValue
                            __CodegenCpp_TryEvalConstInt64 = _TRUE
                        CASE "-"
                            value = leftValue - rightValue
                            __CodegenCpp_TryEvalConstInt64 = _TRUE
                        CASE "*"
                            value = leftValue * rightValue
                            __CodegenCpp_TryEvalConstInt64 = _TRUE
                        CASE "\"
                            IF rightValue <> 0 THEN
                                value = leftValue \ rightValue
                                __CodegenCpp_TryEvalConstInt64 = _TRUE
                            END IF
                        CASE "/"
                            IF rightValue <> 0 THEN
                                value = leftValue \ rightValue
                                __CodegenCpp_TryEvalConstInt64 = _TRUE
                            END IF
                        CASE "MOD"
                            IF rightValue <> 0 THEN
                                value = leftValue MOD rightValue
                                __CodegenCpp_TryEvalConstInt64 = _TRUE
                            END IF
                    END SELECT
                END IF
            END IF
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetRangeConstCount&& (rangeIdx AS LONG)
    DIM totalCount AS _INTEGER64: totalCount = 1
    DIM currentRange AS LONG: currentRange = rangeIdx

    WHILE currentRange <> 0
        DIM lowerIdx AS LONG: lowerIdx = Parser_Nodes(currentRange).firstChild
        DIM upperIdx AS LONG: upperIdx = Parser_Nodes(lowerIdx).nextSibling
        DIM lowerValue AS _INTEGER64
        DIM upperValue AS _INTEGER64
        IF NOT __CodegenCpp_TryEvalConstInt64(lowerIdx, lowerValue) THEN
            __CodegenCpp_GetRangeConstCount = 0
            EXIT FUNCTION
        END IF
        IF NOT __CodegenCpp_TryEvalConstInt64(upperIdx, upperValue) THEN
            __CodegenCpp_GetRangeConstCount = 0
            EXIT FUNCTION
        END IF

        totalCount = totalCount * (upperValue - lowerValue + 1)
        currentRange = Parser_Nodes(currentRange).nextSibling
    WEND

    __CodegenCpp_GetRangeConstCount = totalCount
END FUNCTION

FUNCTION __CodegenCpp_GetUdtSizeBytes&& (udtName AS STRING)
    DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(udtName)
    IF uIdx = 0 THEN EXIT FUNCTION

    DIM totalBytes AS _INTEGER64
    DIM memberIdx AS LONG
    FOR memberIdx = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
        DIM memberBytes AS _INTEGER64
        SELECT CASE Symbols_UDTMembers(memberIdx).dataType
            CASE SYMBOLS_TYPE_STRING
                IF Symbols_UDTMembers(memberIdx).fixedStringLength > 0 THEN
                    memberBytes = Symbols_UDTMembers(memberIdx).fixedStringLength
                ELSE
                    memberBytes = _SIZE_OF_OFFSET
                END IF
            CASE SYMBOLS_TYPE_UDT
                memberBytes = __CodegenCpp_GetUdtSizeBytes(Symbols_UDTMembers(memberIdx).udtName)
            CASE ELSE
                memberBytes = Symbols_GetTypeSizeBytes(Symbols_UDTMembers(memberIdx).dataType)
        END SELECT

        IF Symbols_UDTMembers(memberIdx).isArray THEN
            DIM arrayCount AS _INTEGER64: arrayCount = __CodegenCpp_GetRangeConstCount(Symbols_UDTMembers(memberIdx).arrayRangeNode)
            IF arrayCount <= 0 THEN
                __CodegenCpp_GetUdtSizeBytes = 0
                EXIT FUNCTION
            END IF
            memberBytes = memberBytes * arrayCount
        END IF

        totalBytes = totalBytes + memberBytes
    NEXT

    __CodegenCpp_GetUdtSizeBytes = totalBytes
END FUNCTION

FUNCTION __CodegenCpp_GetValCallType%% (nodeIdx AS LONG)
    __CodegenCpp_GetValCallType = SYMBOLS_TYPE_DOUBLE

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling

    DIM targetType AS LONG: targetType = __CodegenCpp_GetTypeLiteralNodeType(secondArg)
    IF targetType <> SYMBOLS_TYPE_UNKNOWN THEN
        __CodegenCpp_GetValCallType = targetType
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetCastCallType%% (nodeIdx AS LONG)
    __CodegenCpp_GetCastCallType = SYMBOLS_TYPE_UNKNOWN

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM targetType AS LONG: targetType = __CodegenCpp_GetTypeLiteralNodeType(firstArg)
    IF targetType <> SYMBOLS_TYPE_UNKNOWN THEN
        __CodegenCpp_GetCastCallType = targetType
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetValTemplateType$ (targetType AS LONG)
    SELECT CASE targetType
        CASE SYMBOLS_TYPE_BYTE, SYMBOLS_TYPE_INTEGER, SYMBOLS_TYPE_LONG, SYMBOLS_TYPE_INTEGER64, SYMBOLS_TYPE_OFFSET
            __CodegenCpp_GetValTemplateType = "qbx64::Int64"
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET
            __CodegenCpp_GetValTemplateType = "qbx64::Int64"
        CASE ELSE
            __CodegenCpp_GetValTemplateType = "long double"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetCIntHelper$ (nodeIdx AS LONG)
    DIM argNode AS LONG
    DIM argType AS LONG: argType = SYMBOLS_TYPE_DOUBLE

    IF nodeIdx <> 0 THEN
        argNode = Parser_Nodes(nodeIdx).firstChild
    END IF
    IF argNode <> 0 THEN
        argType = __CodegenCpp_GetNodeType(argNode)
    END IF

    SELECT CASE argType
        CASE SYMBOLS_TYPE_BYTE, SYMBOLS_TYPE_INTEGER, SYMBOLS_TYPE_LONG, SYMBOLS_TYPE_BIT
            __CodegenCpp_GetCIntHelper = "func_cint_long"
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UBIT
            __CodegenCpp_GetCIntHelper = "func_cint_ulong"
        CASE SYMBOLS_TYPE_INTEGER64, SYMBOLS_TYPE_OFFSET
            __CodegenCpp_GetCIntHelper = "func_cint_int64"
        CASE SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET
            __CodegenCpp_GetCIntHelper = "func_cint_uint64"
        CASE SYMBOLS_TYPE_FLOAT
            __CodegenCpp_GetCIntHelper = "func_cint_float"
        CASE ELSE
            __CodegenCpp_GetCIntHelper = "func_cint_double"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetPrintUsingHelper$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_STRING
            __CodegenCpp_GetPrintUsingHelper = "print_using"
        CASE SYMBOLS_TYPE_SINGLE
            __CodegenCpp_GetPrintUsingHelper = "print_using_single"
        CASE SYMBOLS_TYPE_DOUBLE
            __CodegenCpp_GetPrintUsingHelper = "print_using_double"
        CASE SYMBOLS_TYPE_FLOAT
            __CodegenCpp_GetPrintUsingHelper = "print_using_float"
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_UBIT
            __CodegenCpp_GetPrintUsingHelper = "print_using_uinteger64"
        CASE ELSE
            __CodegenCpp_GetPrintUsingHelper = "print_using_integer64"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetPrintUsingCastType$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_SINGLE, SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
            __CodegenCpp_GetPrintUsingCastType = __CodegenCpp_GetCType(dataType)
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_UBIT
            __CodegenCpp_GetPrintUsingCastType = "qbx64::Int64"
        CASE ELSE
            __CodegenCpp_GetPrintUsingCastType = "qbx64::Int64"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetPrintSep$ (nodeIdx AS LONG, itemIndex AS LONG)
    DIM separators AS STRING: separators = Parser_Nodes(nodeIdx).rawValue
    IF itemIndex >= 1 _ANDALSO itemIndex <= LEN(separators) THEN
        __CodegenCpp_GetPrintSep = MID$(separators, itemIndex, 1)
    ELSE
        __CodegenCpp_GetPrintSep = " "
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetLastPrintSep$ (nodeIdx AS LONG)
    DIM separators AS STRING: separators = Parser_Nodes(nodeIdx).rawValue
    IF LEN(separators) > 0 THEN
        __CodegenCpp_GetLastPrintSep = RIGHT$(separators, 1)
    ELSE
        __CodegenCpp_GetLastPrintSep = " "
    END IF
END FUNCTION

FUNCTION __CodegenCpp_DimHasFollowingInitAssign%% (dimNodeIdx AS LONG)
    IF dimNodeIdx = 0 THEN EXIT FUNCTION

    DIM assignNodeIdx AS LONG: assignNodeIdx = Parser_Nodes(dimNodeIdx).nextSibling
    IF assignNodeIdx = 0 THEN EXIT FUNCTION
    IF Parser_Nodes(assignNodeIdx).nodeType <> PARSER_NODE_TYPE_ASSIGN THEN EXIT FUNCTION

    DIM targetNodeIdx AS LONG: targetNodeIdx = VAL(Parser_Nodes(assignNodeIdx).value)
    IF targetNodeIdx = 0 THEN EXIT FUNCTION
    IF Parser_Nodes(targetNodeIdx).nodeType <> PARSER_NODE_TYPE_IDENTIFIER THEN EXIT FUNCTION

    __CodegenCpp_DimHasFollowingInitAssign = (Parser_Nodes(targetNodeIdx).value = Parser_Nodes(dimNodeIdx).value)
END FUNCTION

SUB __CodegenCpp_ResetLocalDeclState
    __CodegenCpp_LocalDeclCount = 0
    REDIM __CodegenCpp_LocalDeclNames(0 TO 0) AS STRING
END SUB

SUB __CodegenCpp_ResetLoopExitState
    __CodegenCpp_LoopExitDepth = 0
    __CodegenCpp_LoopExitLabelCount = 0
    REDIM __CodegenCpp_LoopExitKinds(0 TO 16) AS STRING
    REDIM __CodegenCpp_LoopExitLabels(0 TO 16) AS STRING
END SUB

FUNCTION __CodegenCpp_NewLoopExitLabel$ (loopKind AS STRING)
    __CodegenCpp_LoopExitLabelCount = __CodegenCpp_LoopExitLabelCount + 1
    __CodegenCpp_NewLoopExitLabel = "__qb64pe_exit_" + LCASE$(loopKind) + "_" + _TRIM$(STR$(__CodegenCpp_LoopExitLabelCount))
END FUNCTION

SUB __CodegenCpp_PushLoopExit (loopKind AS STRING, exitLabel AS STRING)
    __CodegenCpp_LoopExitDepth = __CodegenCpp_LoopExitDepth + 1
    IF __CodegenCpp_LoopExitDepth > UBOUND(__CodegenCpp_LoopExitKinds) THEN
        REDIM _PRESERVE __CodegenCpp_LoopExitKinds(0 TO UBOUND(__CodegenCpp_LoopExitKinds) + 16) AS STRING
        REDIM _PRESERVE __CodegenCpp_LoopExitLabels(0 TO UBOUND(__CodegenCpp_LoopExitLabels) + 16) AS STRING
    END IF
    __CodegenCpp_LoopExitKinds(__CodegenCpp_LoopExitDepth) = loopKind
    __CodegenCpp_LoopExitLabels(__CodegenCpp_LoopExitDepth) = exitLabel
END SUB

SUB __CodegenCpp_PopLoopExit
    IF __CodegenCpp_LoopExitDepth = 0 THEN EXIT SUB
    __CodegenCpp_LoopExitKinds(__CodegenCpp_LoopExitDepth) = ""
    __CodegenCpp_LoopExitLabels(__CodegenCpp_LoopExitDepth) = ""
    __CodegenCpp_LoopExitDepth = __CodegenCpp_LoopExitDepth - 1
END SUB

FUNCTION __CodegenCpp_GetLoopExitLabel$ (loopKind AS STRING)
    DIM loopIdx AS LONG
    FOR loopIdx = __CodegenCpp_LoopExitDepth TO 1 STEP -1
        IF __CodegenCpp_LoopExitKinds(loopIdx) = loopKind THEN
            __CodegenCpp_GetLoopExitLabel = __CodegenCpp_LoopExitLabels(loopIdx)
            EXIT FUNCTION
        END IF
    NEXT
    __CodegenCpp_GetLoopExitLabel = ""
END FUNCTION

FUNCTION __CodegenCpp_HasLocalDecl%% (declName AS STRING)
    DIM i AS LONG
    FOR i = 1 TO __CodegenCpp_LocalDeclCount
        IF __CodegenCpp_LocalDeclNames(i) = declName THEN
            __CodegenCpp_HasLocalDecl = _TRUE
            EXIT FUNCTION
        END IF
    NEXT
END FUNCTION

SUB __CodegenCpp_RememberLocalDecl (declName AS STRING)
    IF LEN(declName) = 0 _ORELSE __CodegenCpp_HasLocalDecl(declName) THEN EXIT SUB

    __CodegenCpp_LocalDeclCount = __CodegenCpp_LocalDeclCount + 1
    REDIM _PRESERVE __CodegenCpp_LocalDeclNames(0 TO __CodegenCpp_LocalDeclCount) AS STRING
    __CodegenCpp_LocalDeclNames(__CodegenCpp_LocalDeclCount) = declName
END SUB

FUNCTION __CodegenCpp_GetOldStringName$ (paramName AS STRING)
    __CodegenCpp_GetOldStringName = "s" + paramName + "_old"
END FUNCTION

FUNCTION __CodegenCpp_IsScalarStringParam%% (paramNodeIdx AS LONG)
    IF paramNodeIdx = 0 THEN EXIT FUNCTION
    IF Parser_Nodes(paramNodeIdx).nodeType <> PARSER_NODE_TYPE_PARAM THEN EXIT FUNCTION

    DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(paramNodeIdx).value)
    IF symIdx = 0 THEN EXIT FUNCTION

    __CodegenCpp_IsScalarStringParam = (Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING _ANDALSO NOT Symbols_Symbols(symIdx).isArrayParameter)
END FUNCTION

SUB __CodegenCpp_GenerateStringParamTemps (procNodeIdx AS LONG, f AS LONG)
    IF procNodeIdx = 0 THEN EXIT SUB

    DIM paramNodeIdx AS LONG: paramNodeIdx = Parser_Nodes(procNodeIdx).firstChild
    WHILE paramNodeIdx <> 0 _ANDALSO Parser_Nodes(paramNodeIdx).nodeType = PARSER_NODE_TYPE_PARAM
        IF __CodegenCpp_IsScalarStringParam(paramNodeIdx) THEN
            PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetOldStringName(Parser_Nodes(paramNodeIdx).value) + " = NULL;"
        END IF
        paramNodeIdx = Parser_Nodes(paramNodeIdx).nextSibling
    WEND
END SUB

SUB __CodegenCpp_GenStrParamTempInits (procNodeIdx AS LONG, f AS LONG)
    IF procNodeIdx = 0 THEN EXIT SUB

    DIM paramNodeIdx AS LONG: paramNodeIdx = Parser_Nodes(procNodeIdx).firstChild
    WHILE paramNodeIdx <> 0 _ANDALSO Parser_Nodes(paramNodeIdx).nodeType = PARSER_NODE_TYPE_PARAM
        IF __CodegenCpp_IsScalarStringParam(paramNodeIdx) THEN
            DIM paramName AS STRING: paramName = Parser_Nodes(paramNodeIdx).value
            DIM oldStringName AS STRING: oldStringName = __CodegenCpp_GetOldStringName(paramName)
            PRINT #f, "if (s" + paramName + " != NULL && (s" + paramName + "->tmp || s" + paramName + "->fixed || s" + paramName + "->readonly)) {"
            PRINT #f, oldStringName + " = s" + paramName + ";"
            PRINT #f, "if (" + oldStringName + "->cmem_descriptor) s" + paramName + " = qbx64::qbs_new_cmem(" + oldStringName + "->len, 0); else s" + paramName + " = qbx64::qbs_new(" + oldStringName + "->len, 0);"
            PRINT #f, "std::memcpy(s" + paramName + "->chr, " + oldStringName + "->chr, " + oldStringName + "->len);"
            PRINT #f, "}"
        END IF
        paramNodeIdx = Parser_Nodes(paramNodeIdx).nextSibling
    WEND
END SUB

SUB __CodegenCpp_GenStrParamTempCleanup (procNodeIdx AS LONG, f AS LONG)
    IF procNodeIdx = 0 THEN EXIT SUB

    DIM paramNodeIdx AS LONG: paramNodeIdx = Parser_Nodes(procNodeIdx).firstChild
    WHILE paramNodeIdx <> 0 _ANDALSO Parser_Nodes(paramNodeIdx).nodeType = PARSER_NODE_TYPE_PARAM
        IF __CodegenCpp_IsScalarStringParam(paramNodeIdx) THEN
            DIM paramName AS STRING: paramName = Parser_Nodes(paramNodeIdx).value
            DIM oldStringName AS STRING: oldStringName = __CodegenCpp_GetOldStringName(paramName)
            PRINT #f, "if (" + oldStringName + " != NULL) {"
            PRINT #f, "if (" + oldStringName + "->fixed) qbx64::qbs_set(" + oldStringName + ", s" + paramName + ");"
            PRINT #f, "qbx64::qbs_free(s" + paramName + ");"
            PRINT #f, "}"
        END IF
        paramNodeIdx = Parser_Nodes(paramNodeIdx).nextSibling
    WEND
END SUB

FUNCTION __CodegenCpp_IsPrintLayoutCall%% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN EXIT FUNCTION
    IF Parser_Nodes(nodeIdx).nodeType <> PARSER_NODE_TYPE_CALL THEN EXIT FUNCTION

    DIM callName AS STRING: callName = UCASE$(__Symbols_StripSuffix(Parser_Nodes(nodeIdx).value))
    __CodegenCpp_IsPrintLayoutCall = (callName = "TAB" _ORELSE callName = "SPC")
END FUNCTION

FUNCTION __CodegenCpp_GetUnaryCallType%% (nodeIdx AS LONG)
    __CodegenCpp_GetUnaryCallType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    IF firstArg <> 0 THEN
        __CodegenCpp_GetUnaryCallType = __CodegenCpp_GetNodeType(firstArg)
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetMinMaxCallType%% (nodeIdx AS LONG)
    DIM currentType AS LONG: currentType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling

    IF firstArg <> 0 THEN
        currentType = __CodegenCpp_GetNodeType(firstArg)
    END IF
    IF secondArg <> 0 THEN
        currentType = __CodegenCpp_GetPromotedNumericType(currentType, __CodegenCpp_GetNodeType(secondArg))
    END IF
    __CodegenCpp_GetMinMaxCallType = currentType
END FUNCTION

FUNCTION __CodegenCpp_GetClampCallType%% (nodeIdx AS LONG)
    DIM currentType AS LONG: currentType = SYMBOLS_TYPE_LONG

    IF nodeIdx = 0 THEN EXIT FUNCTION

    DIM firstArg AS LONG: firstArg = Parser_Nodes(nodeIdx).firstChild
    DIM secondArg AS LONG
    DIM thirdArg AS LONG
    IF firstArg <> 0 THEN secondArg = Parser_Nodes(firstArg).nextSibling
    IF secondArg <> 0 THEN thirdArg = Parser_Nodes(secondArg).nextSibling

    IF firstArg <> 0 THEN
        currentType = __CodegenCpp_GetNodeType(firstArg)
    END IF
    IF secondArg <> 0 THEN
        currentType = __CodegenCpp_GetPromotedNumericType(currentType, __CodegenCpp_GetNodeType(secondArg))
    END IF
    IF thirdArg <> 0 THEN
        currentType = __CodegenCpp_GetPromotedNumericType(currentType, __CodegenCpp_GetNodeType(thirdArg))
    END IF
    __CodegenCpp_GetClampCallType = currentType
END FUNCTION

FUNCTION __CodegenCpp_GetConstLiteral$ (symIdx AS LONG)
    DIM sym AS Symbols_Symbol: sym = Symbols_Symbols(symIdx)

    SELECT CASE sym.dataType
        CASE SYMBOLS_TYPE_STRING
            __CodegenCpp_GetConstLiteral = "qbx64::qbs_new_txt_len(" + _CHR_QUOTE + __CodegenCpp_EscapeString(sym.constStringValue) + _CHR_QUOTE + ", " + _TRIM$(STR$(LEN(sym.constStringValue))) + ")"
        CASE SYMBOLS_TYPE_SINGLE
            __CodegenCpp_GetConstLiteral = "((float)(" + __CodegenCpp_FormatConstFloat(sym.constFloatValue, SYMBOLS_TYPE_SINGLE) + "))"
        CASE SYMBOLS_TYPE_DOUBLE
            __CodegenCpp_GetConstLiteral = "((double)(" + __CodegenCpp_FormatConstFloat(sym.constFloatValue, SYMBOLS_TYPE_DOUBLE) + "))"
        CASE SYMBOLS_TYPE_FLOAT
            __CodegenCpp_GetConstLiteral = "((long double)(" + __CodegenCpp_FormatConstFloat(sym.constFloatValue, SYMBOLS_TYPE_FLOAT) + "))"
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_UBIT
            __CodegenCpp_GetConstLiteral = "((" + __CodegenCpp_GetCType(sym.dataType) + ")(" + _TRIM$(_TOSTR$(sym.constUIntValue)) + "))"
        CASE ELSE
            __CodegenCpp_GetConstLiteral = "((" + __CodegenCpp_GetCType(sym.dataType) + ")(" + _TRIM$(_TOSTR$(sym.constIntValue)) + "))"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetPromotedNumericType%% (leftType AS LONG, rightType AS LONG)
    __CodegenCpp_GetPromotedNumericType = Symbols_GetPromotedArithmeticType(leftType, rightType)
END FUNCTION

FUNCTION __CodegenCpp_GetOpenModeValue$ (modeName AS STRING)
    SELECT CASE UCASE$(modeName)
        CASE "RANDOM": __CodegenCpp_GetOpenModeValue = "1"
        CASE "BINARY": __CodegenCpp_GetOpenModeValue = "2"
        CASE "INPUT": __CodegenCpp_GetOpenModeValue = "3"
        CASE "OUTPUT": __CodegenCpp_GetOpenModeValue = "4"
        CASE "APPEND": __CodegenCpp_GetOpenModeValue = "5"
        CASE ELSE: __CodegenCpp_GetOpenModeValue = "0"
    END SELECT
END FUNCTION

SUB __CodegenCpp_WriteFile (file AS STRING, content AS STRING)
    DIM f AS LONG: f = FREEFILE
    OPEN file FOR OUTPUT AS #f
    PRINT #f, content;
    CLOSE #f
END SUB

FUNCTION __CodegenCpp_GetUDTMemberType% (udtName AS STRING, mName AS STRING)
    DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(udtName)
    IF uIdx <> 0 THEN
        DIM i AS LONG
        FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            IF UCASE$(Symbols_UDTMembers(i).name) = UCASE$(mName) THEN
                __CodegenCpp_GetUDTMemberType = Symbols_UDTMembers(i).dataType
                EXIT FUNCTION
            END IF
        NEXT
    END IF
    __CodegenCpp_GetUDTMemberType = SYMBOLS_TYPE_LONG
END FUNCTION

FUNCTION __CodegenCpp_GetUDTMemberUDTName$ (udtName AS STRING, mName AS STRING)
    DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(udtName)
    IF uIdx <> 0 THEN
        DIM i AS LONG
        FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            IF UCASE$(Symbols_UDTMembers(i).name) = UCASE$(mName) THEN
                __CodegenCpp_GetUDTMemberUDTName = Symbols_UDTMembers(i).udtName
                EXIT FUNCTION
            END IF
        NEXT
    END IF
    __CodegenCpp_GetUDTMemberUDTName = ""
END FUNCTION

FUNCTION __CodegenCpp_GetMemMemberField$ (memberName AS STRING)
    SELECT CASE UCASE$(memberName)
        CASE "OFFSET": __CodegenCpp_GetMemMemberField = "offset"
        CASE "SIZE": __CodegenCpp_GetMemMemberField = "size"
        CASE "TYPE": __CodegenCpp_GetMemMemberField = "type"
        CASE "ELEMENTSIZE": __CodegenCpp_GetMemMemberField = "elementsize"
        CASE "IMAGE": __CodegenCpp_GetMemMemberField = "image"
        CASE "SOUND": __CodegenCpp_GetMemMemberField = "sound"
        CASE ELSE: __CodegenCpp_GetMemMemberField = LCASE$(memberName)
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetNodeUDTName$ (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __CodegenCpp_GetNodeUDTName = ""
        EXIT FUNCTION
    END IF

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 THEN
                DIM nodeUDTName AS STRING: nodeUDTName = Symbols_Symbols(symIdx).udtName
                IF LEN(nodeUDTName) = 0 THEN
                    nodeUDTName = Symbols_GetBuiltinUDTName(Symbols_Symbols(symIdx).dataType)
                END IF
                __CodegenCpp_GetNodeUDTName = nodeUDTName
            ELSE
                __CodegenCpp_GetNodeUDTName = ""
            END IF
            
        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __CodegenCpp_GetNodeUDTName(node.firstChild)
            IF LEN(parentUDT) > 0 THEN
                __CodegenCpp_GetNodeUDTName = __CodegenCpp_GetUDTMemberUDTName(parentUDT, node.value)
            ELSE
                __CodegenCpp_GetNodeUDTName = ""
            END IF

        CASE PARSER_NODE_TYPE_CALL
            __CodegenCpp_GetNodeUDTName = Symbols_GetBuiltinUDTName(Parser_GetCallType(node.value))
             
        CASE ELSE
            __CodegenCpp_GetNodeUDTName = ""
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetNodeType% (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __CodegenCpp_GetNodeType = SYMBOLS_TYPE_UNKNOWN
        EXIT FUNCTION
    END IF
    
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_STRING_LITERAL
            __CodegenCpp_GetNodeType = SYMBOLS_TYPE_STRING
            
        CASE PARSER_NODE_TYPE_NUMBER_LITERAL
            __CodegenCpp_GetNodeType = Symbols_GetNumberLiteralType(node.value)

        CASE PARSER_NODE_TYPE_TYPE_LITERAL
            __CodegenCpp_GetNodeType = VAL(node.value)
            
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 THEN
                __CodegenCpp_GetNodeType = Symbols_Symbols(symIdx).dataType
            ELSE
                __CodegenCpp_GetNodeType = Symbols_GetTypeFromSuffix(node.rawValue, SYMBOLS_TYPE_SINGLE)
            END IF
            
        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __CodegenCpp_GetNodeUDTName(node.firstChild)
            IF LEN(parentUDT) > 0 THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetUDTMemberType(parentUDT, node.value)
            ELSE
                __CodegenCpp_GetNodeType = SYMBOLS_TYPE_SINGLE
            END IF
            
        CASE PARSER_NODE_TYPE_BINARY_OP
            DIM leftType AS LONG: leftType = __CodegenCpp_GetNodeType(node.firstChild)
            IF node.value = "+" THEN
                IF leftType = SYMBOLS_TYPE_STRING THEN
                    __CodegenCpp_GetNodeType = SYMBOLS_TYPE_STRING
                ELSE
                    __CodegenCpp_GetNodeType = leftType
                END IF
            ELSEIF node.value = "/" THEN
                __CodegenCpp_GetNodeType = SYMBOLS_TYPE_FLOAT
            ELSEIF node.value = "=" _ORELSE node.value = "<>" _ORELSE node.value = "<" _ORELSE node.value = ">" _ORELSE node.value = "<=" _ORELSE node.value = ">=" THEN
                __CodegenCpp_GetNodeType = SYMBOLS_TYPE_LONG
            ELSE
                __CodegenCpp_GetNodeType = leftType
            END IF
            
        CASE PARSER_NODE_TYPE_CALL
            IF UCASE$(node.value) = "_IIF" THEN
                DIM iifCondIdx AS LONG: iifCondIdx = node.firstChild
                DIM iifTrueIdx AS LONG
                DIM iifFalseIdx AS LONG
                IF iifCondIdx <> 0 THEN iifTrueIdx = Parser_Nodes(iifCondIdx).nextSibling
                IF iifTrueIdx <> 0 THEN iifFalseIdx = Parser_Nodes(iifTrueIdx).nextSibling

                DIM iifTrueType AS LONG: iifTrueType = __CodegenCpp_GetNodeType(iifTrueIdx)
                DIM iifFalseType AS LONG: iifFalseType = __CodegenCpp_GetNodeType(iifFalseIdx)

                IF iifTrueType = SYMBOLS_TYPE_STRING _ANDALSO iifFalseType = SYMBOLS_TYPE_STRING THEN
                    __CodegenCpp_GetNodeType = SYMBOLS_TYPE_STRING
                ELSE
                    __CodegenCpp_GetNodeType = __CodegenCpp_GetPromotedNumericType(iifTrueType, iifFalseType)
                END IF
            ELSEIF UCASE$(node.value) = "VAL" THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetValCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_CAST" THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetCastCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_MIN" _ORELSE UCASE$(node.value) = "_MAX" THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetMinMaxCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "_CLAMP" THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetClampCallType(nodeIdx)
            ELSEIF UCASE$(node.value) = "INT" _ORELSE UCASE$(node.value) = "FIX" THEN
                __CodegenCpp_GetNodeType = __CodegenCpp_GetUnaryCallType(nodeIdx)
            ELSE
                __CodegenCpp_GetNodeType = Parser_GetCallType(node.value)
            END IF

        CASE PARSER_NODE_TYPE_UNARY_OP
            __CodegenCpp_GetNodeType = __CodegenCpp_GetNodeType(node.firstChild)
              
        CASE ELSE
            __CodegenCpp_GetNodeType = SYMBOLS_TYPE_UNKNOWN
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_IsArrayReference%% (nodeIdx AS LONG)
    IF nodeIdx <> 0 THEN
        IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS _ANDALSO Parser_Nodes(nodeIdx).firstChild = 0 THEN
            __CodegenCpp_IsArrayReference = _TRUE
            EXIT FUNCTION
        END IF
    END IF

    __CodegenCpp_IsArrayReference = _FALSE
END FUNCTION

FUNCTION __CodegenCpp_GetMemTypeBits$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BYTE: __CodegenCpp_GetMemTypeBits = "129"
        CASE SYMBOLS_TYPE_INTEGER: __CodegenCpp_GetMemTypeBits = "130"
        CASE SYMBOLS_TYPE_LONG: __CodegenCpp_GetMemTypeBits = "132"
        CASE SYMBOLS_TYPE_INTEGER64: __CodegenCpp_GetMemTypeBits = "136"
        CASE SYMBOLS_TYPE_SINGLE: __CodegenCpp_GetMemTypeBits = "260"
        CASE SYMBOLS_TYPE_DOUBLE: __CodegenCpp_GetMemTypeBits = "264"
        CASE SYMBOLS_TYPE_FLOAT: __CodegenCpp_GetMemTypeBits = "288"
        CASE SYMBOLS_TYPE_UBYTE: __CodegenCpp_GetMemTypeBits = "1153"
        CASE SYMBOLS_TYPE_UINTEGER: __CodegenCpp_GetMemTypeBits = "1154"
        CASE SYMBOLS_TYPE_ULONG: __CodegenCpp_GetMemTypeBits = "1156"
        CASE SYMBOLS_TYPE_UINTEGER64: __CodegenCpp_GetMemTypeBits = "1160"
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetMemTypeBits = "(8192 + 128 + (qbx64::Int32)sizeof(qbx64::Offset))"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetMemTypeBits = "(8192 + 128 + 1024 + (qbx64::Int32)sizeof(qbx64::UOffset))"
        CASE SYMBOLS_TYPE_MEM: __CodegenCpp_GetMemTypeBits = "4096"
        CASE SYMBOLS_TYPE_STRING: __CodegenCpp_GetMemTypeBits = "512"
        CASE ELSE: __CodegenCpp_GetMemTypeBits = "0"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetNodeMemTypeBits$ (nodeIdx AS LONG)
    DIM typeBits AS STRING: typeBits = __CodegenCpp_GetMemTypeBits(__CodegenCpp_GetNodeType(nodeIdx))
    IF __CodegenCpp_IsArrayReference(nodeIdx) THEN
        __CodegenCpp_GetNodeMemTypeBits = "(" + typeBits + " + 65536)"
    ELSE
        __CodegenCpp_GetNodeMemTypeBits = typeBits
    END IF
END FUNCTION

SUB __CodegenCpp_GenerateAddressOf (nodeIdx AS LONG, f AS LONG)
    IF __CodegenCpp_IsArrayReference(nodeIdx) THEN
        PRINT #f, "((qbx64::Offset)(&";
        __CodegenCpp_GenerateExpression nodeIdx, f
        PRINT #f, "[0]))";
    ELSE
        PRINT #f, "((qbx64::Offset)(&";
        __CodegenCpp_GenerateExpression nodeIdx, f
        PRINT #f, "))";
    END IF
END SUB

SUB __CodegenCpp_GenerateLValueAddress (nodeIdx AS LONG, f AS LONG)
    PRINT #f, "(&";
    __CodegenCpp_GenerateExpression nodeIdx, f
    PRINT #f, ")";
END SUB

SUB __CodegenCpp_GenerateNodeSizeOf (nodeIdx AS LONG, f AS LONG)
    DIM arraySymIdx AS LONG: arraySymIdx = __CodegenCpp_GetArraySymbolIdx(nodeIdx)
    DIM fixedStringLength AS LONG: fixedStringLength = __CodegenCpp_GetFixedStrLen(nodeIdx)
    DIM typeSizeExpr AS STRING: typeSizeExpr = __CodegenCpp_GetTypeSizeExpr(__CodegenCpp_GetNodeType(nodeIdx))
    DIM nodeUdtName AS STRING: nodeUdtName = __CodegenCpp_GetNodeUDTName(nodeIdx)
    DIM udtSizeBytes AS _INTEGER64
    IF LEN(nodeUdtName) > 0 THEN udtSizeBytes = __CodegenCpp_GetUdtSizeBytes(nodeUdtName)
    IF __CodegenCpp_IsArrayReference(nodeIdx) _ANDALSO arraySymIdx <> 0 THEN
        PRINT #f, "((qbx64::Offset)(";
        __CodegenCpp_GenArrTotalCount arraySymIdx, f
        PRINT #f, " * (" + __CodegenCpp_GetArrElemSizeExpr(arraySymIdx) + ")))";
    ELSEIF __CodegenCpp_GetNodeType(nodeIdx) = SYMBOLS_TYPE_STRING _ANDALSO fixedStringLength > 0 THEN
        PRINT #f, "((qbx64::Offset)" + _TRIM$(STR$(fixedStringLength)) + ")";
    ELSEIF __CodegenCpp_GetNodeType(nodeIdx) = SYMBOLS_TYPE_UDT _ANDALSO udtSizeBytes > 0 THEN
        PRINT #f, "((qbx64::Offset)(" + _TRIM$(_TOSTR$(udtSizeBytes)) + "))";
    ELSEIF LEN(typeSizeExpr) > 0 THEN
        PRINT #f, "((qbx64::Offset)(" + typeSizeExpr + "))";
    ELSE
        PRINT #f, "((qbx64::Offset)sizeof(";
        __CodegenCpp_GenerateExpression nodeIdx, f
        PRINT #f, "))";
    END IF
END SUB

SUB __CodegenCpp_GenerateNodeElementSizeOf (nodeIdx AS LONG, f AS LONG)
    DIM arraySymIdx AS LONG: arraySymIdx = __CodegenCpp_GetArraySymbolIdx(nodeIdx)
    DIM fixedStringLength AS LONG: fixedStringLength = __CodegenCpp_GetFixedStrLen(nodeIdx)
    DIM typeSizeExpr AS STRING: typeSizeExpr = __CodegenCpp_GetTypeSizeExpr(__CodegenCpp_GetNodeType(nodeIdx))
    DIM nodeUdtName AS STRING: nodeUdtName = __CodegenCpp_GetNodeUDTName(nodeIdx)
    DIM udtSizeBytes AS _INTEGER64
    IF LEN(nodeUdtName) > 0 THEN udtSizeBytes = __CodegenCpp_GetUdtSizeBytes(nodeUdtName)
    IF __CodegenCpp_IsArrayReference(nodeIdx) _ANDALSO arraySymIdx <> 0 THEN
        PRINT #f, "((qbx64::Offset)(" + __CodegenCpp_GetArrElemSizeExpr(arraySymIdx) + "))";
    ELSEIF __CodegenCpp_GetNodeType(nodeIdx) = SYMBOLS_TYPE_STRING _ANDALSO fixedStringLength > 0 THEN
        PRINT #f, "((qbx64::Offset)" + _TRIM$(STR$(fixedStringLength)) + ")";
    ELSEIF __CodegenCpp_GetNodeType(nodeIdx) = SYMBOLS_TYPE_UDT _ANDALSO udtSizeBytes > 0 THEN
        PRINT #f, "((qbx64::Offset)(" + _TRIM$(_TOSTR$(udtSizeBytes)) + "))";
    ELSEIF LEN(typeSizeExpr) > 0 THEN
        PRINT #f, "((qbx64::Offset)(" + typeSizeExpr + "))";
    ELSE
        PRINT #f, "((qbx64::Offset)sizeof(";
        __CodegenCpp_GenerateExpression nodeIdx, f
        IF __CodegenCpp_IsArrayReference(nodeIdx) THEN
            PRINT #f, "[0]";
        END IF
        PRINT #f, "))";
    END IF
END SUB

FUNCTION __CodegenCpp_IsProcedureIdentifier%% (nodeIdx AS LONG)
    IF nodeIdx <> 0 THEN
        IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_IDENTIFIER THEN
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx <> 0 THEN
                __CodegenCpp_IsProcedureIdentifier = Symbols_Symbols(symIdx).isProcedure
                EXIT FUNCTION
            END IF
        END IF
    END IF

    __CodegenCpp_IsProcedureIdentifier = _FALSE
END FUNCTION

FUNCTION __CodegenCpp_GetProcedureCName$ (procName AS STRING)
    __CodegenCpp_GetProcedureCName = UCASE$(__Symbols_EncodeDots(__Symbols_StripSuffix(procName)))
END FUNCTION

FUNCTION __CodegenCpp_GetGeneratedFuncName$ (procName AS STRING)
    __CodegenCpp_GetGeneratedFuncName = "FUNC_" + __CodegenCpp_GetProcedureCName(procName)
END FUNCTION

FUNCTION __CodegenCpp_GetGeneratedSubName$ (procName AS STRING)
    __CodegenCpp_GetGeneratedSubName = "SUB_" + __CodegenCpp_GetProcedureCName(procName)
END FUNCTION

FUNCTION __CodegenCpp_GetFunctionResultName$ (procName AS STRING)
    DIM procBase AS STRING: procBase = __Symbols_StripSuffix(procName)
    __CodegenCpp_GetFunctionResultName = Symbols_MakeScopedLocalName(procBase, procName)
END FUNCTION

SUB __CodegenCpp_GenerateProcedureValue (nodeIdx AS LONG, f AS LONG)
    IF __CodegenCpp_IsProcedureIdentifier(nodeIdx) THEN
        PRINT #f, __CodegenCpp_GetGeneratedFuncName(Parser_Nodes(nodeIdx).value) + "()";
    ELSE
        __CodegenCpp_GenerateExpression nodeIdx, f
    END IF
END SUB

FUNCTION __CodegenCpp_FindProcedureNode& (nodeIdx AS LONG, procName AS STRING)
    IF nodeIdx = 0 THEN
        __CodegenCpp_FindProcedureNode = 0
        EXIT FUNCTION
    END IF

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    IF (node.nodeType = PARSER_NODE_TYPE_FUNCTION _ORELSE node.nodeType = PARSER_NODE_TYPE_SUB) _ANDALSO UCASE$(node.value) = UCASE$(__Symbols_EncodeDots(__Symbols_StripSuffix(procName))) THEN
        __CodegenCpp_FindProcedureNode = nodeIdx
        EXIT FUNCTION
    END IF

    DIM child AS LONG: child = node.firstChild
    WHILE child <> 0
        DIM foundIdx AS LONG: foundIdx = __CodegenCpp_FindProcedureNode(child, procName)
        IF foundIdx <> 0 THEN
            __CodegenCpp_FindProcedureNode = foundIdx
            EXIT FUNCTION
        END IF
        child = Parser_Nodes(child).nextSibling
    WEND

    __CodegenCpp_FindProcedureNode = 0
END FUNCTION

FUNCTION __CodegenCpp_GetProcedureNode& (procName AS STRING)
    __CodegenCpp_GetProcedureNode = __CodegenCpp_FindProcedureNode(Parser_ASTRoot, procName)
END FUNCTION

FUNCTION __CodegenCpp_GetArraySymbolIdx& (nodeIdx AS LONG)
    IF nodeIdx <> 0 THEN
        SELECT CASE Parser_Nodes(nodeIdx).nodeType
            CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
                DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
                IF symIdx <> 0 THEN
                    IF Symbols_Symbols(symIdx).isArray THEN
                        __CodegenCpp_GetArraySymbolIdx = symIdx
                        EXIT FUNCTION
                    END IF
                END IF
        END SELECT
    END IF

    __CodegenCpp_GetArraySymbolIdx = 0
END FUNCTION

FUNCTION __CodegenCpp_GetArrayLowerBoundName$ (symName AS STRING)
    __CodegenCpp_GetArrayLowerBoundName = "__qb64pe_arr_lbound_" + symName
END FUNCTION

FUNCTION __CodegenCpp_GetArrayUpperBoundName$ (symName AS STRING)
    __CodegenCpp_GetArrayUpperBoundName = "__qb64pe_arr_ubound_" + symName
END FUNCTION

FUNCTION __CodegenCpp_GetArrLBNameDim$ (symName AS STRING, dimension AS LONG)
    __CodegenCpp_GetArrLBNameDim = "__qb64pe_arr_lbound_" + symName + "_" + _TRIM$(STR$(dimension))
END FUNCTION

FUNCTION __CodegenCpp_GetArrUBNameDim$ (symName AS STRING, dimension AS LONG)
    __CodegenCpp_GetArrUBNameDim = "__qb64pe_arr_ubound_" + symName + "_" + _TRIM$(STR$(dimension))
END FUNCTION

FUNCTION __CodegenCpp_GetArrRangeNode& (firstRangeNode AS LONG, dimension AS LONG)
    DIM rangeNode AS LONG: rangeNode = firstRangeNode
    DIM currentDimension AS LONG: currentDimension = 1
    WHILE rangeNode <> 0
        IF currentDimension = dimension THEN
            __CodegenCpp_GetArrRangeNode = rangeNode
            EXIT FUNCTION
        END IF
        currentDimension = currentDimension + 1
        rangeNode = Parser_Nodes(rangeNode).nextSibling
    WEND
    __CodegenCpp_GetArrRangeNode = 0
END FUNCTION

FUNCTION __CodegenCpp_GetArrayElementType$ (symIdx AS LONG)
    IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
        __CodegenCpp_GetArrayElementType = "struct_" + Symbols_Symbols(symIdx).udtName
    ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
        __CodegenCpp_GetArrayElementType = "qbx64::qbs *"
    ELSE
        __CodegenCpp_GetArrayElementType = __CodegenCpp_GetStorageCType(Symbols_Symbols(symIdx).dataType)
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetArrElemSizeExpr$ (symIdx AS LONG)
    IF symIdx = 0 THEN
        __CodegenCpp_GetArrElemSizeExpr = "0"
    ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
        __CodegenCpp_GetArrElemSizeExpr = _TRIM$(_TOSTR$(__CodegenCpp_GetUdtSizeBytes(Symbols_Symbols(symIdx).udtName)))
    ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING _ANDALSO Symbols_Symbols(symIdx).fixedStringLength > 0 THEN
        __CodegenCpp_GetArrElemSizeExpr = _TRIM$(STR$(Symbols_Symbols(symIdx).fixedStringLength))
    ELSE
        DIM typeSizeExpr AS STRING: typeSizeExpr = __CodegenCpp_GetTypeSizeExpr(Symbols_Symbols(symIdx).dataType)
        IF LEN(typeSizeExpr) > 0 THEN
            __CodegenCpp_GetArrElemSizeExpr = typeSizeExpr
        ELSE
            __CodegenCpp_GetArrElemSizeExpr = "sizeof(" + __CodegenCpp_GetArrayElementType(symIdx) + ")"
        END IF
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetFixedStrLen& (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __CodegenCpp_GetFixedStrLen = 0
        EXIT FUNCTION
    END IF

    SELECT CASE Parser_Nodes(nodeIdx).nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx <> 0 THEN
                __CodegenCpp_GetFixedStrLen = Symbols_Symbols(symIdx).fixedStringLength
                EXIT FUNCTION
            END IF

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __CodegenCpp_GetNodeUDTName(Parser_Nodes(nodeIdx).firstChild)
            DIM memberIdx AS LONG: memberIdx = Symbols_GetUDTMemberIdx(parentUDT, Parser_Nodes(nodeIdx).value)
            IF memberIdx <> 0 THEN
                __CodegenCpp_GetFixedStrLen = Symbols_UDTMembers(memberIdx).fixedStringLength
                EXIT FUNCTION
            END IF
    END SELECT

    __CodegenCpp_GetFixedStrLen = 0
END FUNCTION

FUNCTION __CodegenCpp_GetBitLength& (nodeIdx AS LONG)
    IF nodeIdx = 0 THEN
        __CodegenCpp_GetBitLength = 0
        EXIT FUNCTION
    END IF

    SELECT CASE Parser_Nodes(nodeIdx).nodeType
        CASE PARSER_NODE_TYPE_IDENTIFIER, PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx <> 0 THEN
                __CodegenCpp_GetBitLength = Symbols_Symbols(symIdx).bitLength
                EXIT FUNCTION
            END IF

        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            DIM parentUDT AS STRING: parentUDT = __CodegenCpp_GetNodeUDTName(Parser_Nodes(nodeIdx).firstChild)
            DIM memberIdx AS LONG: memberIdx = Symbols_GetUDTMemberIdx(parentUDT, Parser_Nodes(nodeIdx).value)
            IF memberIdx <> 0 THEN
                __CodegenCpp_GetBitLength = Symbols_UDTMembers(memberIdx).bitLength
                EXIT FUNCTION
            END IF
    END SELECT

    __CodegenCpp_GetBitLength = 0
END FUNCTION

SUB __CodegenCpp_GenBitExpr (valueIdx AS LONG, targetType AS LONG, bitLength AS LONG, f AS LONG)
    DIM normalizedBitLength AS LONG: normalizedBitLength = bitLength
    IF normalizedBitLength <= 0 THEN normalizedBitLength = 1

    IF targetType = SYMBOLS_TYPE_UBIT THEN
        PRINT #f, "__qb64pe_norm_ubit((qbx64::UInt64)(";
    ELSE
        PRINT #f, "__qb64pe_norm_sbit((qbx64::Int64)(";
    END IF
    __CodegenCpp_GenerateExpression valueIdx, f
    PRINT #f, "), " + _TRIM$(STR$(normalizedBitLength)) + ")";
END SUB

SUB __CodegenCpp_GenArrLBBySymDim (symIdx AS LONG, dimension AS LONG, f AS LONG)
    IF symIdx = 0 THEN
        PRINT #f, "1";
        EXIT SUB
    END IF

    IF Symbols_Symbols(symIdx).isDynamicArray THEN
        PRINT #f, __CodegenCpp_GetArrLBNameDim(Symbols_Symbols(symIdx).name, dimension);
    ELSEIF Symbols_Symbols(symIdx).isArrayParameter THEN
        PRINT #f, __CodegenCpp_GetArrayLowerBoundName(Symbols_Symbols(symIdx).name);
    ELSE
        DIM rangeNode AS LONG: rangeNode = __CodegenCpp_GetArrRangeNode(Symbols_Symbols(symIdx).arrayRangeNode, dimension)
        IF rangeNode <> 0 _ANDALSO Parser_Nodes(rangeNode).firstChild <> 0 THEN
            __CodegenCpp_GenerateExpression Parser_Nodes(rangeNode).firstChild, f
        ELSE
            PRINT #f, "1";
        END IF
    END IF
END SUB

SUB __CodegenCpp_GenArrUBBySymDim (symIdx AS LONG, dimension AS LONG, f AS LONG)
    IF symIdx = 0 THEN
        PRINT #f, "1";
        EXIT SUB
    END IF

    IF Symbols_Symbols(symIdx).isDynamicArray THEN
        PRINT #f, __CodegenCpp_GetArrUBNameDim(Symbols_Symbols(symIdx).name, dimension);
    ELSEIF Symbols_Symbols(symIdx).isArrayParameter THEN
        PRINT #f, __CodegenCpp_GetArrayUpperBoundName(Symbols_Symbols(symIdx).name);
    ELSE
        DIM rangeNode AS LONG: rangeNode = __CodegenCpp_GetArrRangeNode(Symbols_Symbols(symIdx).arrayRangeNode, dimension)
        IF rangeNode <> 0 THEN
            DIM lowerIdx AS LONG: lowerIdx = Parser_Nodes(rangeNode).firstChild
            DIM upperIdx AS LONG: upperIdx = Parser_Nodes(lowerIdx).nextSibling
            IF upperIdx <> 0 THEN
                __CodegenCpp_GenerateExpression upperIdx, f
                EXIT SUB
            END IF
        END IF
        PRINT #f, "1";
    END IF
END SUB

SUB __CodegenCpp_GenArrLBBySym (symIdx AS LONG, f AS LONG)
    __CodegenCpp_GenArrLBBySymDim symIdx, 1, f
END SUB

SUB __CodegenCpp_GenArrUBBySym (symIdx AS LONG, f AS LONG)
    __CodegenCpp_GenArrUBBySymDim symIdx, 1, f
END SUB

SUB __CodegenCpp_GenArrLBByNode (nodeIdx AS LONG, f AS LONG)
    __CodegenCpp_GenArrLBBySym __CodegenCpp_GetArraySymbolIdx(nodeIdx), f
END SUB

SUB __CodegenCpp_GenArrUBByNode (nodeIdx AS LONG, f AS LONG)
    __CodegenCpp_GenArrUBBySym __CodegenCpp_GetArraySymbolIdx(nodeIdx), f
END SUB

SUB __CodegenCpp_GenDeclArrDims (firstRangeIdx AS LONG, f AS LONG)
    DIM rangeIdx AS LONG: rangeIdx = firstRangeIdx
    WHILE rangeIdx <> 0
        DIM lowerIdx AS LONG: lowerIdx = Parser_Nodes(rangeIdx).firstChild
        DIM upperIdx AS LONG: upperIdx = Parser_Nodes(lowerIdx).nextSibling
        PRINT #f, "[((";
        __CodegenCpp_GenerateExpression upperIdx, f
        PRINT #f, ") - (";
        __CodegenCpp_GenerateExpression lowerIdx, f
        PRINT #f, ") + 1)]";
        rangeIdx = Parser_Nodes(rangeIdx).nextSibling
    WEND
END SUB

SUB __CodegenCpp_GenArrCountBySymDim (symIdx AS LONG, dimension AS LONG, f AS LONG)
    PRINT #f, "(((";
    __CodegenCpp_GenArrUBBySymDim symIdx, dimension, f
    PRINT #f, ") - (";
    __CodegenCpp_GenArrLBBySymDim symIdx, dimension, f
    PRINT #f, ") + 1))";
END SUB

SUB __CodegenCpp_GenArrTotalCount (symIdx AS LONG, f AS LONG)
    DIM dimension AS LONG
    PRINT #f, "(";
    FOR dimension = 1 TO Symbols_Symbols(symIdx).arrayDimensions
        IF dimension > 1 THEN PRINT #f, " * ";
        __CodegenCpp_GenArrCountBySymDim symIdx, dimension, f
    NEXT
    PRINT #f, ")";
END SUB

SUB __CodegenCpp_GenBitArrayBytes (symIdx AS LONG, f AS LONG)
    DIM bitLength AS LONG: bitLength = 1
    IF symIdx <> 0 THEN bitLength = __CodegenCpp_GetNormalizedBitLength(Symbols_Symbols(symIdx).bitLength)

    PRINT #f, "(((";
    __CodegenCpp_GenArrTotalCount symIdx, f
    PRINT #f, ") * " + _TRIM$(STR$(bitLength)) + " + 7) / 8 + 7)";
END SUB

SUB __CodegenCpp_GenRangeCount (rangeIdx AS LONG, f AS LONG)
    DIM currentRange AS LONG: currentRange = rangeIdx
    DIM firstRange AS _BYTE: firstRange = _TRUE
    PRINT #f, "(";
    WHILE currentRange <> 0
        IF NOT firstRange THEN PRINT #f, " * ";
        DIM lowerIdx AS LONG: lowerIdx = Parser_Nodes(currentRange).firstChild
        DIM upperIdx AS LONG: upperIdx = Parser_Nodes(lowerIdx).nextSibling
        PRINT #f, "(((";
        __CodegenCpp_GenerateExpression upperIdx, f
        PRINT #f, ") - (";
        __CodegenCpp_GenerateExpression lowerIdx, f
        PRINT #f, ") + 1))";
        firstRange = _FALSE
        currentRange = Parser_Nodes(currentRange).nextSibling
    WEND
    IF firstRange THEN PRINT #f, "0";
    PRINT #f, ")";
END SUB

FUNCTION __CodegenCpp_GetUdtInitName$ (udtName AS STRING)
    __CodegenCpp_GetUdtInitName = "__qb64pe_init_udt_" + udtName
END FUNCTION

FUNCTION __CodegenCpp_GetUdtArrInitName$ (udtName AS STRING)
    __CodegenCpp_GetUdtArrInitName = "__qb64pe_init_udt_arr_" + udtName
END FUNCTION

FUNCTION __CodegenCpp_GetUdtFreeName$ (udtName AS STRING)
    __CodegenCpp_GetUdtFreeName = "__qb64pe_free_udt_" + udtName
END FUNCTION

FUNCTION __CodegenCpp_GetUdtArrFreeName$ (udtName AS STRING)
    __CodegenCpp_GetUdtArrFreeName = "__qb64pe_free_udt_arr_" + udtName
END FUNCTION

SUB __CodegenCpp_GenUdtInitFns (f AS LONG)
    DIM uIdx AS LONG
    FOR uIdx = 1 TO Symbols_UDTCount
        PRINT #f, "static inline void " + __CodegenCpp_GetUdtInitName(Symbols_UDTs(uIdx).name) + "(struct_" + Symbols_UDTs(uIdx).name + " *value);"
        PRINT #f, "static inline void " + __CodegenCpp_GetUdtArrInitName(Symbols_UDTs(uIdx).name) + "(struct_" + Symbols_UDTs(uIdx).name + " *values, qbx64::Offset start, qbx64::Offset count);"
        PRINT #f, "static inline void " + __CodegenCpp_GetUdtFreeName(Symbols_UDTs(uIdx).name) + "(struct_" + Symbols_UDTs(uIdx).name + " *value);"
        PRINT #f, "static inline void " + __CodegenCpp_GetUdtArrFreeName(Symbols_UDTs(uIdx).name) + "(struct_" + Symbols_UDTs(uIdx).name + " *values, qbx64::Offset start, qbx64::Offset count);"
    NEXT

    FOR uIdx = 1 TO Symbols_UDTCount
        DIM udtName AS STRING: udtName = Symbols_UDTs(uIdx).name
        DIM initFuncName AS STRING: initFuncName = __CodegenCpp_GetUdtInitName(udtName)
        DIM initArrFuncName AS STRING: initArrFuncName = __CodegenCpp_GetUdtArrInitName(udtName)
        DIM freeFuncName AS STRING: freeFuncName = __CodegenCpp_GetUdtFreeName(udtName)
        DIM freeArrFuncName AS STRING: freeArrFuncName = __CodegenCpp_GetUdtArrFreeName(udtName)

        PRINT #f, "static inline void " + initFuncName + "(struct_" + udtName + " *value) {"
        PRINT #f, "if (value == NULL) return;"

        DIM memberIdx AS LONG
        FOR memberIdx = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            DIM memberName AS STRING: memberName = Symbols_UDTMembers(memberIdx).name
            IF Symbols_UDTMembers(memberIdx).dataType = SYMBOLS_TYPE_STRING THEN
                IF Symbols_UDTMembers(memberIdx).isArray THEN
                    PRINT #f, "for (qbx64::Offset __qb64pe_member_idx = 0; __qb64pe_member_idx < ";
                    __CodegenCpp_GenRangeCount Symbols_UDTMembers(memberIdx).arrayRangeNode, f
                    PRINT #f, "; ++__qb64pe_member_idx) {"
                    IF Symbols_UDTMembers(memberIdx).fixedStringLength > 0 THEN
                        PRINT #f, "__qb64pe_init_fixed(&((qbx64::qbs **)(&value->s" + memberName + "))[__qb64pe_member_idx], " + _TRIM$(STR$(Symbols_UDTMembers(memberIdx).fixedStringLength)) + ");"
                    ELSE
                        PRINT #f, "((qbx64::qbs **)(&value->s" + memberName + "))[__qb64pe_member_idx] = qbx64::nothingstring;"
                    END IF
                    PRINT #f, "}"
                ELSEIF Symbols_UDTMembers(memberIdx).fixedStringLength > 0 THEN
                    PRINT #f, "__qb64pe_init_fixed(&value->s" + memberName + ", " + _TRIM$(STR$(Symbols_UDTMembers(memberIdx).fixedStringLength)) + ");"
                ELSE
                    PRINT #f, "value->s" + memberName + " = qbx64::nothingstring;"
                END IF
            ELSEIF Symbols_UDTMembers(memberIdx).dataType = SYMBOLS_TYPE_UDT THEN
                IF Symbols_UDTMembers(memberIdx).isArray THEN
                    PRINT #f, "for (qbx64::Offset __qb64pe_member_idx = 0; __qb64pe_member_idx < ";
                    __CodegenCpp_GenRangeCount Symbols_UDTMembers(memberIdx).arrayRangeNode, f
                    PRINT #f, "; ++__qb64pe_member_idx) {"
                    PRINT #f, __CodegenCpp_GetUdtInitName(Symbols_UDTMembers(memberIdx).udtName) + "(&((struct_" + Symbols_UDTMembers(memberIdx).udtName + "*)(&value->u" + memberName + "))[__qb64pe_member_idx]);"
                    PRINT #f, "}"
                ELSE
                    PRINT #f, __CodegenCpp_GetUdtInitName(Symbols_UDTMembers(memberIdx).udtName) + "(&value->u" + memberName + ");"
                END IF
            END IF
        NEXT
        PRINT #f, "}"

        PRINT #f, "static inline void " + initArrFuncName + "(struct_" + udtName + " *values, qbx64::Offset start, qbx64::Offset count) {"
        PRINT #f, "if (values == NULL) return;"
        PRINT #f, "for (qbx64::Offset __qb64pe_idx = start; __qb64pe_idx < count; ++__qb64pe_idx) " + initFuncName + "(&values[__qb64pe_idx]);"
        PRINT #f, "}"

        PRINT #f, "static inline void " + freeFuncName + "(struct_" + udtName + " *value) {"
        PRINT #f, "if (value == NULL) return;"

        FOR memberIdx = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            memberName = Symbols_UDTMembers(memberIdx).name
            IF Symbols_UDTMembers(memberIdx).dataType = SYMBOLS_TYPE_STRING THEN
                IF Symbols_UDTMembers(memberIdx).isArray THEN
                    PRINT #f, "__qb64pe_free_qbs_range((qbx64::qbs **)(&value->s" + memberName + "), 0, ";
                    __CodegenCpp_GenRangeCount Symbols_UDTMembers(memberIdx).arrayRangeNode, f
                    PRINT #f, ");"
                ELSE
                    PRINT #f, "if (value->s" + memberName + " != NULL && value->s" + memberName + " != qbx64::nothingstring) qbx64::qbs_free(value->s" + memberName + ");"
                END IF
            ELSEIF Symbols_UDTMembers(memberIdx).dataType = SYMBOLS_TYPE_UDT THEN
                IF Symbols_UDTMembers(memberIdx).isArray THEN
                    PRINT #f, __CodegenCpp_GetUdtArrFreeName(Symbols_UDTMembers(memberIdx).udtName) + "((struct_" + Symbols_UDTMembers(memberIdx).udtName + "*)(&value->u" + memberName + "), 0, ";
                    __CodegenCpp_GenRangeCount Symbols_UDTMembers(memberIdx).arrayRangeNode, f
                    PRINT #f, ");"
                ELSE
                    PRINT #f, __CodegenCpp_GetUdtFreeName(Symbols_UDTMembers(memberIdx).udtName) + "(&value->u" + memberName + ");"
                END IF
            END IF
        NEXT
        PRINT #f, "}"

        PRINT #f, "static inline void " + freeArrFuncName + "(struct_" + udtName + " *values, qbx64::Offset start, qbx64::Offset count) {"
        PRINT #f, "if (values == NULL) return;"
        PRINT #f, "for (qbx64::Offset __qb64pe_idx = start; __qb64pe_idx < count; ++__qb64pe_idx) " + freeFuncName + "(&values[__qb64pe_idx]);"
        PRINT #f, "}"
    NEXT
END SUB

SUB __CodegenCpp_GenArrLinIndex (symIdx AS LONG, argNode AS LONG, f AS LONG)
    DIM currentArg AS LONG: currentArg = argNode
    DIM dimension AS LONG: dimension = 1
    DIM remainingCount AS LONG

    WHILE currentArg <> 0
        IF dimension > 1 THEN PRINT #f, " + ";
        PRINT #f, "(qbx64::array_check((";
        __CodegenCpp_GenerateExpression currentArg, f
        PRINT #f, ") - (";
        __CodegenCpp_GenArrLBBySymDim symIdx, dimension, f
        PRINT #f, "), ";
        __CodegenCpp_GenArrCountBySymDim symIdx, dimension, f
        PRINT #f, "))";

        IF dimension < Symbols_Symbols(symIdx).arrayDimensions THEN
            FOR remainingCount = dimension + 1 TO Symbols_Symbols(symIdx).arrayDimensions
                PRINT #f, " * ";
                __CodegenCpp_GenArrCountBySymDim symIdx, remainingCount, f
            NEXT
        END IF

        currentArg = Parser_Nodes(currentArg).nextSibling
        dimension = dimension + 1
    WEND
END SUB

SUB __CodegenCpp_GeneratePromotedCallArg (nodeIdx AS LONG, targetType AS LONG, f AS LONG)
    IF nodeIdx <> 0 THEN
        IF Parser_Nodes(nodeIdx).nodeType = PARSER_NODE_TYPE_IDENTIFIER THEN
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(Parser_Nodes(nodeIdx).value)
            IF symIdx <> 0 THEN
                IF Symbols_Symbols(symIdx).isConstant THEN
                    IF Symbols_IsFloatType(Symbols_Symbols(symIdx).dataType) _ANDALSO Symbols_IsFloatType(targetType) THEN
                        PRINT #f, "((" + __CodegenCpp_GetCType(targetType) + ")(" + __CodegenCpp_FormatConstFloat(Symbols_Symbols(symIdx).constFloatValue, Symbols_Symbols(symIdx).dataType) + "))";
                        EXIT SUB
                    END IF
                END IF
            END IF
        END IF
    END IF

    __CodegenCpp_GenerateExpression nodeIdx, f
END SUB

SUB __CodegenCpp_GenerateUserCallArguments (procName AS STRING, firstArgNode AS LONG, f AS LONG)
    DIM procNodeIdx AS LONG: procNodeIdx = __CodegenCpp_GetProcedureNode(procName)
    DIM formalParamNode AS LONG
    IF procNodeIdx <> 0 THEN formalParamNode = Parser_Nodes(procNodeIdx).firstChild

    DIM argNode AS LONG: argNode = firstArgNode
    DIM firstArg AS _BYTE: firstArg = _TRUE
    WHILE argNode <> 0
        IF procNodeIdx <> 0 THEN
            WHILE formalParamNode <> 0 _ANDALSO Parser_Nodes(formalParamNode).nodeType <> PARSER_NODE_TYPE_PARAM
                formalParamNode = Parser_Nodes(formalParamNode).nextSibling
            WEND
        END IF

        IF NOT firstArg THEN PRINT #f, ", ";
        __CodegenCpp_GenerateExpression argNode, f
        firstArg = _FALSE

        IF formalParamNode <> 0 THEN
            DIM formalSymIdx AS LONG: formalSymIdx = Symbols_GetIdx(Parser_Nodes(formalParamNode).value)
            IF formalSymIdx <> 0 THEN
                IF Symbols_Symbols(formalSymIdx).isArrayParameter THEN
                    PRINT #f, ", ";
                    __CodegenCpp_GenArrLBByNode argNode, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenArrUBByNode argNode, f
                END IF
            END IF
            formalParamNode = Parser_Nodes(formalParamNode).nextSibling
        END IF

        argNode = Parser_Nodes(argNode).nextSibling
    WEND
END SUB

SUB __CodegenCpp_GenerateExpression (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_STRING_LITERAL
            PRINT #f, "qbx64::qbs_new_txt_len(" + CHR$(34) + __CodegenCpp_EscapeString(node.value) + CHR$(34) + ", " + _TRIM$(STR$(LEN(node.value))) + ")";
            
        CASE PARSER_NODE_TYPE_NUMBER_LITERAL
            PRINT #f, __CodegenCpp_FormatNumberLiteral(node.value);

        CASE PARSER_NODE_TYPE_TYPE_LITERAL
            PRINT #f, node.value;
            
        CASE PARSER_NODE_TYPE_IDENTIFIER
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 THEN
                IF Symbols_Symbols(symIdx).isConstant THEN
                    PRINT #f, __CodegenCpp_GetConstLiteral(symIdx);
                ELSEIF Symbols_Symbols(symIdx).isProcedure THEN
                    PRINT #f, __CodegenCpp_GetGeneratedFuncName(node.value) + "()";
                ELSE
                    PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdx).dataType) + node.value;
                END IF
            ELSEIF UCASE$(node.value) = "_TRUE" THEN
                PRINT #f, "((qbx64::Int64)-1)";
            ELSEIF UCASE$(node.value) = "_FALSE" THEN
                PRINT #f, "((qbx64::Int64)0)";
            ELSE
                DIM implicitType AS LONG: implicitType = Symbols_GetTypeFromSuffix(node.rawValue, SYMBOLS_TYPE_SINGLE)
                PRINT #f, __CodegenCpp_GetCPrefix(implicitType) + __Symbols_EncodeDots(__Symbols_StripSuffix(node.rawValue));
            END IF
            
        CASE PARSER_NODE_TYPE_ARRAY_ACCESS
            DIM symIdxA AS LONG: symIdxA = Symbols_GetIdx(node.value)
            IF symIdxA <> 0 THEN
                IF Parser_Nodes(nodeIdx).firstChild <> 0 _ANDALSO __CodegenCpp_IsBitArraySym(symIdxA) THEN
                    IF Symbols_Symbols(symIdxA).dataType = SYMBOLS_TYPE_UBIT THEN
                        PRINT #f, "qbx64::getubits(";
                    ELSE
                        PRINT #f, "qbx64::getbits(";
                    END IF
                    PRINT #f, _TRIM$(STR$(__CodegenCpp_GetNormalizedBitLength(Symbols_Symbols(symIdxA).bitLength))) + ", (qbx64::UInt8*)(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdxA).dataType) + node.value + "), ";
                    __CodegenCpp_GenArrLinIndex symIdxA, node.firstChild, f
                    PRINT #f, ")";
                    EXIT SELECT
                ELSEIF Symbols_Symbols(symIdxA).dataType = SYMBOLS_TYPE_UDT THEN
                    PRINT #f, "u" + node.value;
                ELSEIF Symbols_Symbols(symIdxA).dataType = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value;
                ELSE
                    PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdxA).dataType) + node.value;
                END IF
            ELSE
                DIM implicitArrayType AS LONG: implicitArrayType = Symbols_GetTypeFromSuffix(node.rawValue, SYMBOLS_TYPE_SINGLE)
                PRINT #f, __CodegenCpp_GetCPrefix(implicitArrayType) + __Symbols_EncodeDots(__Symbols_StripSuffix(node.rawValue));
            END IF
            DIM arg AS LONG: arg = node.firstChild
            IF arg <> 0 THEN
                IF symIdxA <> 0 _ANDALSO Symbols_Symbols(symIdxA).isDynamicArray THEN
                    PRINT #f, "[";
                    __CodegenCpp_GenArrLinIndex symIdxA, arg, f
                    PRINT #f, "]";
                ELSE
                    DIM dimension AS LONG: dimension = 1
                    WHILE arg <> 0
                        PRINT #f, "[qbx64::array_check((";
                        __CodegenCpp_GenerateExpression arg, f
                        IF symIdxA <> 0 THEN
                            PRINT #f, ") - (";
                            __CodegenCpp_GenArrLBBySymDim symIdxA, dimension, f
                            PRINT #f, "), ";
                            __CodegenCpp_GenArrCountBySymDim symIdxA, dimension, f
                            PRINT #f, ")]";
                        ELSE
                            PRINT #f, ") - 1, (qbx64::Offset)-1)]";
                        END IF
                        arg = Parser_Nodes(arg).nextSibling
                        dimension = dimension + 1
                    WEND
                END IF
            END IF
            
        CASE PARSER_NODE_TYPE_MEMBER_ACCESS
            __CodegenCpp_GenerateExpression node.firstChild, f
            DIM parentUDT AS STRING: parentUDT = __CodegenCpp_GetNodeUDTName(node.firstChild)
            DIM mType AS LONG: mType = SYMBOLS_TYPE_LONG
            IF LEN(parentUDT) > 0 THEN
                mType = __CodegenCpp_GetUDTMemberType(parentUDT, node.value)
            END IF
            
            IF parentUDT = "__MEM" THEN
                PRINT #f, "." + __CodegenCpp_GetMemMemberField(node.value);
            ELSEIF mType = SYMBOLS_TYPE_STRING THEN
                PRINT #f, "." + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value;
            ELSEIF mType = SYMBOLS_TYPE_UDT THEN
                PRINT #f, "." + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value;
            ELSE
                PRINT #f, "." + __CodegenCpp_GetCPrefix(mType) + node.value;
            END IF
            
        CASE PARSER_NODE_TYPE_CALL
            DIM fName AS STRING: fName = UCASE$(node.value)
            DIM cppFunc AS STRING
            DIM firstCallArg AS LONG: firstCallArg = node.firstChild
            DIM secondCallArg AS LONG
            DIM thirdCallArg AS LONG
            IF firstCallArg <> 0 THEN secondCallArg = Parser_Nodes(firstCallArg).nextSibling
            IF secondCallArg <> 0 THEN thirdCallArg = Parser_Nodes(secondCallArg).nextSibling

            IF fName = "_OFFSET" THEN
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateAddressOf firstCallArg, f
                ELSE
                    PRINT #f, "0";
                END IF
                EXIT SELECT
            ELSEIF fName = "_MEM" THEN
                PRINT #f, "qbx64::__qb64pe_make_mem_block(";
                IF firstCallArg <> 0 THEN
                    IF secondCallArg = 0 THEN
                        __CodegenCpp_GenerateAddressOf firstCallArg, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateNodeSizeOf firstCallArg, f
                        PRINT #f, ", " + __CodegenCpp_GetNodeMemTypeBits(firstCallArg) + ", ";
                        __CodegenCpp_GenerateNodeElementSizeOf firstCallArg, f
                    ELSE
                        __CodegenCpp_GenerateExpression firstCallArg, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression secondCallArg, f
                        PRINT #f, ", 0, 1";
                    END IF
                ELSE
                    PRINT #f, "0, 0, 0, 1";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            ELSEIF fName = "_MEMNEW" THEN
                PRINT #f, "func__memnew(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            ELSEIF fName = "_MEMIMAGE" THEN
                PRINT #f, "func__memimage(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", 1";
                ELSE
                    PRINT #f, "0, 0";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            ELSEIF fName = "_IIF" THEN
                DIM iifSecondArg AS LONG
                DIM iifThirdArg AS LONG
                IF firstCallArg <> 0 THEN iifSecondArg = Parser_Nodes(firstCallArg).nextSibling
                IF iifSecondArg <> 0 THEN iifThirdArg = Parser_Nodes(iifSecondArg).nextSibling

                PRINT #f, "((";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ") ? (";
                IF iifSecondArg <> 0 THEN
                    __CodegenCpp_GenerateProcedureValue iifSecondArg, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ") : (";
                IF iifThirdArg <> 0 THEN
                    __CodegenCpp_GenerateProcedureValue iifThirdArg, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "HEX" THEN
                DIM hexType AS LONG: hexType = __CodegenCpp_GetNodeType(firstCallArg)
                IF hexType = SYMBOLS_TYPE_SINGLE _ORELSE hexType = SYMBOLS_TYPE_DOUBLE _ORELSE hexType = SYMBOLS_TYPE_FLOAT THEN
                    PRINT #f, "qbx64::func_hex_float(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ")";
                ELSE
                    PRINT #f, "qbx64::func_hex(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", " + _TRIM$(STR$(__CodegenCpp_GetHexChars(firstCallArg))) + ")";
                END IF
                EXIT SELECT
            ELSEIF fName = "OCT" THEN
                DIM octType AS LONG: octType = __CodegenCpp_GetNodeType(firstCallArg)
                IF octType = SYMBOLS_TYPE_SINGLE _ORELSE octType = SYMBOLS_TYPE_DOUBLE _ORELSE octType = SYMBOLS_TYPE_FLOAT THEN
                    PRINT #f, "func_oct_float(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ")";
                ELSE
                    PRINT #f, "func_oct(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", " + _TRIM$(STR$(__CodegenCpp_GetBinOctBits(firstCallArg))) + ")";
                END IF
                EXIT SELECT
            ELSEIF fName = "_BIN" THEN
                DIM binType AS LONG: binType = __CodegenCpp_GetNodeType(firstCallArg)
                IF binType = SYMBOLS_TYPE_SINGLE _ORELSE binType = SYMBOLS_TYPE_DOUBLE _ORELSE binType = SYMBOLS_TYPE_FLOAT THEN
                    PRINT #f, "func__bin_float(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ")";
                ELSE
                    PRINT #f, "func__bin(";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", " + _TRIM$(STR$(__CodegenCpp_GetBinOctBits(firstCallArg))) + ")";
                END IF
                EXIT SELECT
            ELSEIF fName = "_MIN" _ORELSE fName = "_MAX" THEN
                DIM minMaxType AS LONG: minMaxType = __CodegenCpp_GetMinMaxCallType(nodeIdx)
                PRINT #f, "std::" + LCASE$(RIGHT$(fName, 3)) + "<" + __CodegenCpp_GetCType(minMaxType) + ">(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GeneratePromotedCallArg firstCallArg, minMaxType, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ", ";
                IF secondCallArg <> 0 THEN
                    __CodegenCpp_GeneratePromotedCallArg secondCallArg, minMaxType, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            ELSEIF fName = "_CLAMP" THEN
                DIM clampType AS LONG: clampType = __CodegenCpp_GetClampCallType(nodeIdx)
                PRINT #f, "func_clamp<" + __CodegenCpp_GetCType(clampType) + ">(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GeneratePromotedCallArg firstCallArg, clampType, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ", ";
                IF secondCallArg <> 0 THEN
                    __CodegenCpp_GeneratePromotedCallArg secondCallArg, clampType, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ", ";
                IF thirdCallArg <> 0 THEN
                    __CodegenCpp_GeneratePromotedCallArg thirdCallArg, clampType, f
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            ELSEIF fName = "INT" THEN
                DIM intType AS LONG: intType = __CodegenCpp_GetUnaryCallType(nodeIdx)
                PRINT #f, "((" + __CodegenCpp_GetCType(intType) + ")(";
                IF firstCallArg <> 0 THEN
                    IF Symbols_IsFloatType(intType) THEN
                        PRINT #f, "std::floor(";
                        __CodegenCpp_GenerateExpression firstCallArg, f
                        PRINT #f, ")";
                    ELSE
                        __CodegenCpp_GenerateExpression firstCallArg, f
                    END IF
                ELSE
                    PRINT #f, "0";
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "FIX" THEN
                DIM fixType AS LONG: fixType = __CodegenCpp_GetUnaryCallType(nodeIdx)
                IF firstCallArg <> 0 THEN
                    IF fixType = SYMBOLS_TYPE_FLOAT THEN
                        PRINT #f, "func_fix_float(";
                        __CodegenCpp_GenerateExpression firstCallArg, f
                        PRINT #f, ")";
                    ELSEIF fixType = SYMBOLS_TYPE_SINGLE _ORELSE fixType = SYMBOLS_TYPE_DOUBLE THEN
                        PRINT #f, "func_fix_double(";
                        __CodegenCpp_GenerateExpression firstCallArg, f
                        PRINT #f, ")";
                    ELSE
                        PRINT #f, "((" + __CodegenCpp_GetCType(fixType) + ")(";
                        __CodegenCpp_GenerateExpression firstCallArg, f
                        PRINT #f, "))";
                    END IF
                ELSE
                    PRINT #f, "0";
                END IF
                EXIT SELECT
            ELSEIF fName = "_DEFLATE" THEN
                PRINT #f, "func__deflate(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0)"
                END IF
                IF secondCallArg <> 0 THEN
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression secondCallArg, f
                    PRINT #f, ", 1)"
                ELSE
                    PRINT #f, ", 0, 0)"
                END IF
                EXIT SELECT
            ELSEIF fName = "_INFLATE" THEN
                PRINT #f, "func__inflate(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0)"
                END IF
                PRINT #f, ", ";
                IF secondCallArg <> 0 THEN
                    PRINT #f, "(qbx64::Int64)(";
                    __CodegenCpp_GenerateExpression secondCallArg, f
                    PRINT #f, "), 1)"
                ELSE
                    PRINT #f, "0, 0)"
                END IF
                EXIT SELECT
            ELSEIF fName = "_SNDOPEN" THEN
                PRINT #f, "func__sndopen(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0)"
                END IF
                IF secondCallArg <> 0 THEN
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression secondCallArg, f
                    PRINT #f, ", 1)"
                ELSE
                    PRINT #f, ", qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0), 0)"
                END IF
                EXIT SELECT
            ELSEIF fName = "MKI" THEN
                PRINT #f, "i2string((qbx64::Int16)(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0"
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "MKL" THEN
                PRINT #f, "l2string((qbx64::Int32)(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0"
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "MKS" THEN
                PRINT #f, "s2string((float)(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0"
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "MKD" THEN
                PRINT #f, "d2string((double)(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "0"
                END IF
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "VAL" THEN
                DIM valTargetType AS LONG: valTargetType = __CodegenCpp_GetValCallType(nodeIdx)
                PRINT #f, "((" + __CodegenCpp_GetCType(valTargetType) + ")(";
                PRINT #f, "qbx64::qbs_val<" + __CodegenCpp_GetValTemplateType(valTargetType) + ">(";
                IF firstCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                ELSE
                    PRINT #f, "qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0)";
                END IF
                PRINT #f, ")";
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "_CAST" THEN
                DIM castTargetType AS LONG: castTargetType = __CodegenCpp_GetCastCallType(nodeIdx)
                DIM castValueType AS LONG: castValueType = __CodegenCpp_GetNodeType(secondCallArg)
                IF castTargetType = SYMBOLS_TYPE_UNKNOWN THEN
                    Logger_Error "_CAST TYPE unsupported"
                    SYSTEM 1
                END IF
                IF secondCallArg = 0 _ORELSE castValueType = SYMBOLS_TYPE_STRING _ORELSE castValueType = SYMBOLS_TYPE_MEM _ORELSE castValueType = SYMBOLS_TYPE_UDT THEN
                    Logger_Error "Expected numeric argument"
                    SYSTEM 1
                END IF
                PRINT #f, "((" + __CodegenCpp_GetCType(castTargetType) + ")(";
                __CodegenCpp_GenerateExpression secondCallArg, f
                PRINT #f, "))";
                EXIT SELECT
            ELSEIF fName = "LBOUND" _ORELSE fName = "UBOUND" THEN
                DIM boundSymIdx AS LONG: boundSymIdx = __CodegenCpp_GetArraySymbolIdx(firstCallArg)
                IF boundSymIdx <> 0 THEN
                    IF fName = "LBOUND" THEN
                        __CodegenCpp_GenArrLBBySym boundSymIdx, f
                    ELSE
                        __CodegenCpp_GenArrUBBySym boundSymIdx, f
                    END IF
                ELSE
                    PRINT #f, "0";
                END IF
                EXIT SELECT
            ELSEIF fName = "LEN" THEN
                IF firstCallArg <> 0 THEN
                    IF __CodegenCpp_IsArrayReference(firstCallArg) THEN
                        __CodegenCpp_GenerateNodeSizeOf firstCallArg, f
                    ELSEIF __CodegenCpp_GetNodeType(firstCallArg) = SYMBOLS_TYPE_STRING THEN
                        DIM fixedLen AS LONG: fixedLen = __CodegenCpp_GetFixedStrLen(firstCallArg)
                        IF fixedLen > 0 THEN
                            PRINT #f, "((qbx64::Offset)" + _TRIM$(STR$(fixedLen)) + ")";
                        ELSE
                            PRINT #f, "qbx64::qbs_len(";
                            __CodegenCpp_GenerateExpression firstCallArg, f
                            PRINT #f, ")";
                        END IF
                    ELSE
                        __CodegenCpp_GenerateNodeElementSizeOf firstCallArg, f
                    END IF
                ELSE
                    PRINT #f, "0";
                END IF
                EXIT SELECT
            ELSEIF fName = "INSTR" THEN
                PRINT #f, "func_instr(";
                IF firstCallArg <> 0 _ANDALSO secondCallArg <> 0 _ANDALSO thirdCallArg = 0 THEN
                    PRINT #f, "1, ";
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression secondCallArg, f
                    PRINT #f, ", 0";
                ELSEIF firstCallArg <> 0 _ANDALSO secondCallArg <> 0 _ANDALSO thirdCallArg <> 0 THEN
                    __CodegenCpp_GenerateExpression firstCallArg, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression secondCallArg, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression thirdCallArg, f
                    PRINT #f, ", 1";
                ELSE
                    PRINT #f, "1, qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0), qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0), 0";
                END IF
                PRINT #f, ")";
                EXIT SELECT
            END IF
            
            SELECT CASE fName
                CASE "CHR": cppFunc = "qbx64::func_chr"
                CASE "ASC": cppFunc = "qbx64::qbs_asc"
                CASE "LEFT": cppFunc = "qbx64::qbs_left"
                CASE "RIGHT": cppFunc = "qbx64::qbs_right"
                CASE "MID": cppFunc = "qbx64::func_mid"
                CASE "UCASE": cppFunc = "qbx64::qbs_ucase"
                CASE "LCASE": cppFunc = "qbx64::qbs_lcase"
                CASE "STR": cppFunc = "qbx64::qbs_str"
                CASE "VAL": cppFunc = "qbx64::qbs_val<long double>"
                CASE "SPACE": cppFunc = "func_space"
                CASE "STRING": cppFunc = "func_string"
                CASE "TAB": cppFunc = "func_tab"
                CASE "SPC": cppFunc = "func_spc"
                CASE "_PI": cppFunc = "func_pi"
                CASE "_RGB32": cppFunc = "func__rgb32"
                CASE "_RGBA32": cppFunc = "func__rgba32"
                CASE "_RED32": cppFunc = "func__red32"
                CASE "_GREEN32": cppFunc = "func__green32"
                CASE "_BLUE32": cppFunc = "func__blue32"
                CASE "_ALPHA32": cppFunc = "func__alpha32"
                CASE "_HSB32": cppFunc = "func__hsb32"
                CASE "_HSBA32": cppFunc = "func__hsba32"
                CASE "_HUE32": cppFunc = "func__hue32"
                CASE "_SATURATION32": cppFunc = "func__sat32"
                CASE "_BRIGHTNESS32": cppFunc = "func__bri32"
                CASE "_OPENCLIENT": cppFunc = "func__openclient"
                CASE "_CONNECTIONADDRESS": cppFunc = "func__connectionaddress"
                CASE "_STATUSCODE": cppFunc = "func__statusCode"
                CASE "_BASE64ENCODE": cppFunc = "func__base64encode"
                CASE "_BASE64DECODE": cppFunc = "func__base64decode"
                CASE "_STRCMP": cppFunc = "funcscompare"
                CASE "_STRICMP": cppFunc = "funcsnc_compare"
                CASE "LOF": cppFunc = "func_lof"
                CASE "EOF": cppFunc = "func_eof"
                CASE "CINT": cppFunc = __CodegenCpp_GetCIntHelper(nodeIdx)
                CASE "_COMPILEDATE": cppFunc = "func__compdate"
                CASE "_COMPILETIME": cppFunc = "func__comptime"
                CASE "_COMPILERVERSION": cppFunc = "func__compvers"
                CASE "_TOSTR": cppFunc = "qbx64::qbs__tostr"
                CASE "_TRIM": cppFunc = "qbx64::qbs__trim"
                CASE "LTRIM": cppFunc = "qbx64::qbs_ltrim"
                CASE "RTRIM": cppFunc = "qbx64::qbs_rtrim"
                CASE "ABS": cppFunc = "func_abs"
                CASE "SGN": cppFunc = "func_sgn"
                CASE "EXP": cppFunc = "func_exp"
                CASE "LOG": cppFunc = "func_log"
                CASE "SQR": cppFunc = "func_sqr"
                CASE "SIN": cppFunc = "func_sin"
                CASE "COS": cppFunc = "func_cos"
                CASE "TAN": cppFunc = "func_tan"
                CASE "ATN": cppFunc = "func_atn"
                CASE "TIMER": cppFunc = "func_timer"
                CASE "FREEFILE": cppFunc = "func_freefile"
                CASE "_SNDLEN": cppFunc = "func__sndlen"
                CASE ELSE: cppFunc = __CodegenCpp_GetGeneratedFuncName(node.value)
            END SELECT
             
            PRINT #f, cppFunc + "(";
            DIM argCount AS LONG
            DIM argCountNode AS LONG: argCountNode = node.firstChild
            WHILE argCountNode <> 0
                argCount = argCount + 1
                argCountNode = Parser_Nodes(argCountNode).nextSibling
            WEND

            DIM procNodeIdxExpr AS LONG: procNodeIdxExpr = __CodegenCpp_GetProcedureNode(node.value)
            IF procNodeIdxExpr <> 0 THEN
                __CodegenCpp_GenerateUserCallArguments node.value, node.firstChild, f
            ELSE
                DIM argC AS LONG: argC = node.firstChild
                DIM firstArg AS _BYTE: firstArg = _TRUE
                WHILE argC <> 0
                    IF NOT firstArg THEN PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression argC, f
                    firstArg = _FALSE
                    argC = Parser_Nodes(argC).nextSibling
                WEND
            END IF
            
            ' Handle default arguments for specific functions
            IF fName = "MID" THEN
                IF argCount = 2 THEN
                    PRINT #f, ", -1, 0"; ' length omitted, passed bitmask 0
                ELSEIF argCount = 3 THEN
                    PRINT #f, ", 1"; ' passed bitmask 1 (all args provided)
                END IF
            ELSEIF fName = "TIMER" THEN
                IF argCount = 0 THEN
                    PRINT #f, "0.001, 0"; ' passed bitmask 0
                ELSEIF argCount = 1 THEN
                    PRINT #f, ", 1"; ' accuracy provided
                END IF
            ELSEIF fName = "_PI" THEN
                IF argCount = 0 THEN
                    PRINT #f, "0, 0"; ' multiplier omitted
                ELSEIF argCount = 1 THEN
                    PRINT #f, ", 1"; ' multiplier provided
                END IF
            ELSEIF fName = "_TOSTR" THEN
                IF argCount = 1 THEN
                    PRINT #f, ", 0, 0"; ' digits omitted, passed bitmask 0
                ELSEIF argCount = 2 THEN
                    PRINT #f, ", 1"; ' digits provided
                END IF
            END IF
            
            PRINT #f, ")";
            
        CASE PARSER_NODE_TYPE_BINARY_OP
            DIM leftSide AS LONG: leftSide = node.firstChild
            DIM rightSide AS LONG: rightSide = Parser_Nodes(leftSide).nextSibling
            
            IF node.value = "+" THEN
                IF __CodegenCpp_GetNodeType(leftSide) = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, "qbx64::qbs_add(";
                    __CodegenCpp_GenerateExpression leftSide, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression rightSide, f
                    PRINT #f, ")";
                ELSE
                    PRINT #f, "(";
                    __CodegenCpp_GenerateExpression leftSide, f
                    PRINT #f, " + ";
                    __CodegenCpp_GenerateExpression rightSide, f
                    PRINT #f, ")";
                END IF
            ELSEIF node.value = "=" _ORELSE node.value = "<>" _ORELSE node.value = "<" _ORELSE node.value = ">" _ORELSE node.value = "<=" _ORELSE node.value = ">=" THEN
                PRINT #f, "((";
                IF __CodegenCpp_GetNodeType(leftSide) = SYMBOLS_TYPE_STRING THEN
                    DIM qbsFunc AS STRING
                    SELECT CASE node.value
                        CASE "=": qbsFunc = "qbx64::qbs_equal"
                        CASE "<>": qbsFunc = "qbx64::qbs_notequal"
                        CASE "<": qbsFunc = "qbx64::qbs_lessthan"
                        CASE ">": qbsFunc = "qbx64::qbs_greaterthan"
                        CASE "<=": qbsFunc = "qbx64::qbs_lessorequal"
                        CASE ">=": qbsFunc = "qbx64::qbs_greaterorequal"
                    END SELECT
                    PRINT #f, qbsFunc + "(";
                    __CodegenCpp_GenerateExpression leftSide, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression rightSide, f
                    PRINT #f, ")";
                ELSE
                    __CodegenCpp_GenerateExpression leftSide, f
                    DIM cppOp AS STRING: cppOp = node.value
                    IF cppOp = "=" THEN
                        cppOp = "=="
                    ELSEIF cppOp = "<>" THEN
                        cppOp = "!="
                    END IF
                    PRINT #f, " " + cppOp + " ";
                    __CodegenCpp_GenerateExpression rightSide, f
                END IF
                PRINT #f, ") ? -1 : 0)";
            ELSEIF node.value = "^" THEN
                PRINT #f, "pow(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ", ";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, ")";
            ELSEIF node.value = "\" THEN
                PRINT #f, "((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") / (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSEIF node.value = "/" THEN
                PRINT #f, "(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, " / ((long double)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, ")))";
            ELSEIF node.value = "MOD" THEN
                PRINT #f, "((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") % (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSEIF node.value = "AND" _ORELSE node.value = "&" THEN
                PRINT #f, "((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") & (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSEIF node.value = "OR" _ORELSE node.value = "|" THEN
                PRINT #f, "((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") | (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSEIF node.value = "XOR" THEN
                PRINT #f, "((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") ^ (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSEIF node.value = "EQV" THEN
                PRINT #f, "((qbx64::Int64)~((qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ") ^ (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, ")))";
            ELSEIF node.value = "IMP" THEN
                PRINT #f, "((qbx64::Int64)(~(qbx64::Int64)(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, ")) | (qbx64::Int64)(";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, "))";
            ELSE
                PRINT #f, "(";
                __CodegenCpp_GenerateExpression leftSide, f
                PRINT #f, " " + node.value + " ";
                __CodegenCpp_GenerateExpression rightSide, f
                PRINT #f, ")";
            END IF
            
        CASE PARSER_NODE_TYPE_UNARY_OP
            IF node.value = "~" THEN
                PRINT #f, "((qbx64::Int64)~(qbx64::Int64)(";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, "))";
            ELSE
                PRINT #f, "(" + node.value;
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ")";
            END IF
    END SELECT
END SUB

SUB __CodegenCpp_GeneratePrintUsingStatement (nodeIdx AS LONG, f AS LONG)
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    DIM formatIdx AS LONG: formatIdx = node.firstChild
    DIM valueIdx AS LONG
    IF formatIdx <> 0 THEN valueIdx = Parser_Nodes(formatIdx).nextSibling

    IF formatIdx = 0 _ORELSE __CodegenCpp_GetNodeType(formatIdx) <> SYMBOLS_TYPE_STRING THEN
        Logger_Error "Expected PRINT USING formatstring ; ..."
        SYSTEM 1
    END IF

    DIM nodeSuffix AS STRING: nodeSuffix = _TRIM$(STR$(nodeIdx))
    DIM formatVar AS STRING: formatVar = "__qb64pe_print_using_format_" + nodeSuffix
    DIM textVar AS STRING: textVar = "__qb64pe_print_using_text_" + nodeSuffix
    DIM posVar AS STRING: posVar = "__qb64pe_print_using_pos_" + nodeSuffix
    DIM errVar AS STRING: errVar = "__qb64pe_print_using_error_" + nodeSuffix
    DIM newlineFlag AS STRING: newlineFlag = _IIF(node.value = "NEWLINE", "1", "0")

    PRINT #f, "qbx64::qbs *" + formatVar + " = ";
    __CodegenCpp_GenerateExpression formatIdx, f
    PRINT #f, ";"
    PRINT #f, "qbx64::qbs *" + textVar + " = qbx64::qbs_new(0, 0);"
    PRINT #f, "qbx64::Int32 " + posVar + " = 0;"

    WHILE valueIdx <> 0
        DIM valueType AS LONG: valueType = __CodegenCpp_GetNodeType(valueIdx)
        IF valueType = SYMBOLS_TYPE_STRING THEN
            PRINT #f, "if (!qbx64::is_error_pending()) " + posVar + " = print_using(" + formatVar + ", " + posVar + ", " + textVar + ", ";
            __CodegenCpp_GenerateExpression valueIdx, f
            PRINT #f, ");"
        ELSEIF valueType <> SYMBOLS_TYPE_UNKNOWN _ANDALSO valueType <> SYMBOLS_TYPE_MEM _ANDALSO valueType <> SYMBOLS_TYPE_UDT THEN
            DIM helperName AS STRING: helperName = __CodegenCpp_GetPrintUsingHelper(valueType)
            DIM castType AS STRING: castType = __CodegenCpp_GetPrintUsingCastType(valueType)
            PRINT #f, "if (!qbx64::is_error_pending()) " + posVar + " = " + helperName + "(" + formatVar + ", ";
            PRINT #f, "((" + castType + ")(";
            __CodegenCpp_GenerateExpression valueIdx, f
            PRINT #f, ")), " + posVar + ", " + textVar + ");"
        ELSE
            Logger_Error "Expected PRINT USING formatstring ; ..."
            SYSTEM 1
        END IF

        valueIdx = Parser_Nodes(valueIdx).nextSibling
    WEND

    PRINT #f, "if (qbx64::is_error_pending()) { qbx64::Int32 " + errVar + " = qbx64::new_error; qbx64::new_error = 0; qbx64::qbs_print(" + textVar + ", 0); qbx64::new_error = " + errVar + "; } else { qbx64::qbs_print(" + textVar + ", 0);"
    IF node.value = "NEWLINE" THEN
        PRINT #f, "qbx64::qbs_print(qbx64::nothingstring, 1);"
    END IF
    PRINT #f, "}"
    PRINT #f, "qbx64::qbs_free(" + textVar + ");"
    PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
END SUB

SUB __CodegenCpp_GenFilePrintUsingStmt (nodeIdx AS LONG, f AS LONG)
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    DIM fileIdx AS LONG: fileIdx = node.firstChild
    DIM formatIdx AS LONG
    DIM valueIdx AS LONG
    IF fileIdx <> 0 THEN formatIdx = Parser_Nodes(fileIdx).nextSibling
    IF formatIdx <> 0 THEN valueIdx = Parser_Nodes(formatIdx).nextSibling

    IF fileIdx = 0 _ORELSE formatIdx = 0 _ORELSE __CodegenCpp_GetNodeType(formatIdx) <> SYMBOLS_TYPE_STRING THEN
        Logger_Error "Expected PRINT #filenum, USING formatstring ; ..."
        SYSTEM 1
    END IF

    DIM nodeSuffix AS STRING: nodeSuffix = _TRIM$(STR$(nodeIdx))
    DIM fileVar AS STRING: fileVar = "__qb64pe_print_file_" + nodeSuffix
    DIM formatVar AS STRING: formatVar = "__qb64pe_file_print_using_format_" + nodeSuffix
    DIM textVar AS STRING: textVar = "__qb64pe_file_print_using_text_" + nodeSuffix
    DIM posVar AS STRING: posVar = "__qb64pe_file_print_using_pos_" + nodeSuffix
    DIM errVar AS STRING: errVar = "__qb64pe_file_print_using_error_" + nodeSuffix
    DIM newlineFlag AS STRING: newlineFlag = _IIF(node.value = "NEWLINE", "1", "0")

    PRINT #f, "qbx64::Int32 " + fileVar + " = (qbx64::Int32)(";
    __CodegenCpp_GenerateExpression fileIdx, f
    PRINT #f, ");"
    PRINT #f, "qbx64::qbs *" + formatVar + " = ";
    __CodegenCpp_GenerateExpression formatIdx, f
    PRINT #f, ";"
    PRINT #f, "qbx64::qbs *" + textVar + " = qbx64::qbs_new(0, 0);"
    PRINT #f, "qbx64::Int32 " + posVar + " = 0;"

    WHILE valueIdx <> 0
        DIM valueType AS LONG: valueType = __CodegenCpp_GetNodeType(valueIdx)
        IF valueType = SYMBOLS_TYPE_STRING THEN
            PRINT #f, "if (!qbx64::is_error_pending()) " + posVar + " = print_using(" + formatVar + ", " + posVar + ", " + textVar + ", ";
            __CodegenCpp_GenerateExpression valueIdx, f
            PRINT #f, ");"
        ELSEIF valueType <> SYMBOLS_TYPE_UNKNOWN _ANDALSO valueType <> SYMBOLS_TYPE_MEM _ANDALSO valueType <> SYMBOLS_TYPE_UDT THEN
            DIM helperName AS STRING: helperName = __CodegenCpp_GetPrintUsingHelper(valueType)
            DIM castType AS STRING: castType = __CodegenCpp_GetPrintUsingCastType(valueType)
            PRINT #f, "if (!qbx64::is_error_pending()) " + posVar + " = " + helperName + "(" + formatVar + ", ";
            PRINT #f, "((" + castType + ")(";
            __CodegenCpp_GenerateExpression valueIdx, f
            PRINT #f, ")), " + posVar + ", " + textVar + ");"
        ELSE
            Logger_Error "Expected PRINT #filenum, USING formatstring ; ..."
            SYSTEM 1
        END IF

        valueIdx = Parser_Nodes(valueIdx).nextSibling
    WEND

    PRINT #f, "if (qbx64::is_error_pending()) { qbx64::Int32 " + errVar + " = qbx64::new_error; qbx64::new_error = 0; sub_file_print(" + fileVar + ", " + textVar + ", 0, 0, 0); qbx64::new_error = " + errVar + "; } else { sub_file_print(" + fileVar + ", " + textVar + ", 0, 0, " + newlineFlag + "); }"
    PRINT #f, "qbx64::qbs_free(" + textVar + ");"
    PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
END SUB

SUB __CodegenCpp_GenerateLocalDimDecl (nodeIdx AS LONG, f AS LONG, allowDirectInit AS _BYTE)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
    IF symIdx = 0 _ORELSE Symbols_Symbols(symIdx).isShared _ORELSE __CodegenCpp_HasLocalDecl(node.value) THEN EXIT SUB

    __CodegenCpp_RememberLocalDecl node.value

    DIM hasInitAssign AS _BYTE: hasInitAssign = (allowDirectInit _ANDALSO __CodegenCpp_DimHasFollowingInitAssign(nodeIdx))
    IF Symbols_Symbols(symIdx).isDynamicArray THEN
        IF __CodegenCpp_IsBitArraySym(symIdx) THEN
            PRINT #f, "qbx64::UInt8 *" + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdx).dataType) + node.value + " = NULL;"
        ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
            PRINT #f, "qbx64::qbs **" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = NULL;"
        ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
            PRINT #f, "struct struct_" + Symbols_Symbols(symIdx).udtName + " *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value + " = NULL;"
        ELSE
            PRINT #f, __CodegenCpp_GetCType(Symbols_Symbols(symIdx).dataType) + " *" + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdx).dataType) + node.value + " = NULL;"
        END IF

        DIM dimIdx AS LONG
        FOR dimIdx = 1 TO Symbols_Symbols(symIdx).arrayDimensions
            PRINT #f, "qbx64::Offset " + __CodegenCpp_GetArrLBNameDim(node.value, dimIdx) + " = 0;"
            PRINT #f, "qbx64::Offset " + __CodegenCpp_GetArrUBNameDim(node.value, dimIdx) + " = -1;"
        NEXT
    ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
        PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value;
        IF Symbols_Symbols(symIdx).isArray THEN
            __CodegenCpp_GenDeclArrDims Symbols_Symbols(symIdx).arrayRangeNode, f
            PRINT #f, " = {};"
        ELSEIF Symbols_Symbols(symIdx).fixedStringLength > 0 THEN
            PRINT #f, " = NULL;"
        ELSEIF hasInitAssign THEN
            PRINT #f, " = NULL;"
        ELSE
            PRINT #f, " = qbx64::nothingstring;"
        END IF
    ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
        PRINT #f, "struct struct_" + Symbols_Symbols(symIdx).udtName + " " + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value;
        IF Symbols_Symbols(symIdx).isArray THEN
            __CodegenCpp_GenDeclArrDims Symbols_Symbols(symIdx).arrayRangeNode, f
        END IF
        PRINT #f, " = {};"
        IF Symbols_Symbols(symIdx).isArray THEN
            PRINT #f, __CodegenCpp_GetUdtArrInitName(Symbols_Symbols(symIdx).udtName) + "(&" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value + "[0], 0, ";
            __CodegenCpp_GenArrTotalCount symIdx, f
            PRINT #f, ");"
        ELSE
            PRINT #f, __CodegenCpp_GetUdtInitName(Symbols_Symbols(symIdx).udtName) + "(&" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value + ");"
        END IF
    ELSE
        PRINT #f, __CodegenCpp_GetCType(Symbols_Symbols(symIdx).dataType) + " " + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdx).dataType) + node.value;
        IF __CodegenCpp_IsBitArraySym(symIdx) THEN
            PRINT #f, "[";
            __CodegenCpp_GenBitArrayBytes symIdx, f
            PRINT #f, "] = {0}";
        ELSEIF Symbols_Symbols(symIdx).isArray THEN
            __CodegenCpp_GenDeclArrDims Symbols_Symbols(symIdx).arrayRangeNode, f
            IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_MEM THEN
                PRINT #f, " = {}";
            ELSE
                PRINT #f, " = {0}";
            END IF
        ELSEIF NOT hasInitAssign _ORELSE Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_MEM THEN
            IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_MEM THEN
                PRINT #f, " = {}";
            ELSE
                PRINT #f, " = 0";
            END IF
        END IF
        PRINT #f, ";"
    END IF
END SUB

SUB __CodegenCpp_GenerateLocalDecls (nodeIdx AS LONG, f AS LONG, allowDirectInit AS _BYTE)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)

    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                __CodegenCpp_GenerateLocalDecls child, f, allowDirectInit
                child = Parser_Nodes(child).nextSibling
            WEND

        CASE PARSER_NODE_TYPE_IF, PARSER_NODE_TYPE_FOR, PARSER_NODE_TYPE_WHILE, PARSER_NODE_TYPE_DO, PARSER_NODE_TYPE_SELECT, PARSER_NODE_TYPE_CASE
            DIM nestedChild AS LONG: nestedChild = node.firstChild
            WHILE nestedChild <> 0
                __CodegenCpp_GenerateLocalDecls nestedChild, f, _FALSE
                nestedChild = Parser_Nodes(nestedChild).nextSibling
            WEND

        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            ' Procedure headers are handled separately.

        CASE PARSER_NODE_TYPE_DIM
            __CodegenCpp_GenerateLocalDimDecl nodeIdx, f, allowDirectInit
    END SELECT
END SUB

SUB __CodegenCpp_GenerateLocalStringCleanup (nodeIdx AS LONG, excludeName AS STRING, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB

    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)

    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK, PARSER_NODE_TYPE_IF, PARSER_NODE_TYPE_FOR, PARSER_NODE_TYPE_WHILE, PARSER_NODE_TYPE_DO, PARSER_NODE_TYPE_SELECT, PARSER_NODE_TYPE_CASE
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                __CodegenCpp_GenerateLocalStringCleanup child, excludeName, f
                child = Parser_Nodes(child).nextSibling
            WEND

        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            ' Procedure headers are handled separately.

        CASE PARSER_NODE_TYPE_DIM
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 _ANDALSO NOT Symbols_Symbols(symIdx).isShared THEN
                IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
                    IF Symbols_Symbols(symIdx).isArray THEN
                        IF Symbols_Symbols(symIdx).isDynamicArray THEN
                            PRINT #f, "if (s" + node.value + " != NULL) { __qb64pe_free_qbs_range(s" + node.value + ", 0, ";
                            __CodegenCpp_GenArrTotalCount symIdx, f
                            PRINT #f, "); free(s" + node.value + "); s" + node.value + " = NULL; }"
                        ELSE
                            PRINT #f, "__qb64pe_free_qbs_range(s" + node.value + ", 0, ";
                            __CodegenCpp_GenArrTotalCount symIdx, f
                            PRINT #f, ");"
                        END IF
                    ELSEIF node.value <> excludeName THEN
                        PRINT #f, "if (s" + node.value + " != NULL && s" + node.value + " != qbx64::nothingstring) qbx64::qbs_free(s" + node.value + ");"
                    END IF
                ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
                    IF Symbols_Symbols(symIdx).isArray THEN
                        IF Symbols_Symbols(symIdx).isDynamicArray THEN
                            PRINT #f, "if (u" + node.value + " != NULL) { " + __CodegenCpp_GetUdtArrFreeName(Symbols_Symbols(symIdx).udtName) + "(u" + node.value + ", 0, ";
                            __CodegenCpp_GenArrTotalCount symIdx, f
                            PRINT #f, "); free(u" + node.value + "); u" + node.value + " = NULL; }"
                        ELSE
                            PRINT #f, __CodegenCpp_GetUdtArrFreeName(Symbols_Symbols(symIdx).udtName) + "(u" + node.value + ", 0, ";
                            __CodegenCpp_GenArrTotalCount symIdx, f
                            PRINT #f, ");"
                        END IF
                    ELSE
                        PRINT #f, __CodegenCpp_GetUdtFreeName(Symbols_Symbols(symIdx).udtName) + "(&u" + node.value + ");"
                    END IF
                END IF
            END IF
    END SELECT
END SUB

SUB __CodegenCpp_GenerateNode (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    'Logger_Trace "Generating C++ for node type: " + STR$(node.nodeType)
    
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                DIM childNode AS Parser_Node: childNode = Parser_Nodes(child)

                IF childNode.nodeType = PARSER_NODE_TYPE_FUNCTION _ORELSE childNode.nodeType = PARSER_NODE_TYPE_SUB _ORELSE childNode.nodeType = PARSER_NODE_TYPE_TYPE_DEF THEN
                    __CodegenCpp_GenerateNode child, f
                ELSEIF childNode.nodeType = PARSER_NODE_TYPE_LABEL THEN
                    __CodegenCpp_GenerateNode child, f
                ELSE
                    __CodegenCpp_GenerateNode child, f
                    PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
                END IF

                child = Parser_Nodes(child).nextSibling
            WEND
            
        CASE PARSER_NODE_TYPE_DIM
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            IF symIdx <> 0 _ANDALSO Symbols_Symbols(symIdx).isShared THEN
                ' Declared in global.txt
            END IF
            
        CASE PARSER_NODE_TYPE_ASSIGN
            DIM targetIdx AS LONG: targetIdx = VAL(node.value)
            DIM targetNode AS Parser_Node: targetNode = Parser_Nodes(targetIdx)
            IF targetNode.nodeType = PARSER_NODE_TYPE_CALL THEN
                DIM targetName AS STRING: targetName = UCASE$(__Symbols_StripSuffix(targetNode.value))
                IF targetName = "MID" THEN
                    DIM destArg AS LONG: destArg = targetNode.firstChild
                    DIM startArg AS LONG
                    IF destArg <> 0 THEN startArg = Parser_Nodes(destArg).nextSibling
                    DIM lenArg AS LONG
                    IF startArg <> 0 THEN lenArg = Parser_Nodes(startArg).nextSibling
                    DIM lengthPassed AS _BYTE: lengthPassed = _IIF(lenArg <> 0, 1, 0)

                    PRINT #f, "sub_mid(";
                    __CodegenCpp_GenerateExpression destArg, f
                    PRINT #f, ", ";
                    IF startArg <> 0 THEN
                        __CodegenCpp_GenerateExpression startArg, f
                    ELSE
                        PRINT #f, "1"
                    END IF
                    PRINT #f, ", ";
                    IF lenArg <> 0 THEN
                        __CodegenCpp_GenerateExpression lenArg, f
                    ELSE
                        PRINT #f, "0"
                    END IF
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression node.firstChild, f
                    PRINT #f, ", " + _TRIM$(STR$(lengthPassed)) + ");"
                    EXIT SELECT
                END IF
            END IF
            DIM targetType AS LONG: targetType = __CodegenCpp_GetNodeType(targetIdx)
            DIM fixedStringLength AS LONG: fixedStringLength = __CodegenCpp_GetFixedStrLen(targetIdx)
            IF targetType = SYMBOLS_TYPE_STRING _ANDALSO fixedStringLength > 0 THEN
                PRINT #f, "__qb64pe_assign_fixed(&";
                __CodegenCpp_GenerateExpression targetIdx, f
                PRINT #f, ", " + _TRIM$(STR$(fixedStringLength)) + ", ";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ");"
                EXIT SELECT
            END IF
            IF targetType = SYMBOLS_TYPE_STRING THEN
                PRINT #f, "__qb64pe_assign_string(&";
                __CodegenCpp_GenerateExpression targetIdx, f
                PRINT #f, ", ";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ");"
                EXIT SELECT
            END IF
            IF __CodegenCpp_IsBitArrayElem(targetIdx) THEN
                DIM targetSymIdx AS LONG: targetSymIdx = Symbols_GetIdx(Parser_Nodes(targetIdx).value)
                PRINT #f, "setbits(" + _TRIM$(STR$(__CodegenCpp_GetNormalizedBitLength(Symbols_Symbols(targetSymIdx).bitLength))) + ", (qbx64::UInt8*)(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(targetSymIdx).dataType) + Parser_Nodes(targetIdx).value + "), ";
                __CodegenCpp_GenArrLinIndex targetSymIdx, Parser_Nodes(targetIdx).firstChild, f
                PRINT #f, ", ";
                __CodegenCpp_GenBitExpr node.firstChild, targetType, Symbols_Symbols(targetSymIdx).bitLength, f
                PRINT #f, ");"
                EXIT SELECT
            END IF
            __CodegenCpp_GenerateExpression targetIdx, f
            PRINT #f, " = ";
            IF Symbols_IsBitType(targetType) THEN
                __CodegenCpp_GenBitExpr node.firstChild, targetType, __CodegenCpp_GetBitLength(targetIdx), f
            ELSE
                __CodegenCpp_GenerateExpression node.firstChild, f
            END IF
            PRINT #f, ";"

        CASE PARSER_NODE_TYPE_REDIM, PARSER_NODE_TYPE_REDIM_PRESERVE
            DIM redimSymIdx AS LONG: redimSymIdx = Symbols_GetIdx(node.value)
            IF redimSymIdx <> 0 THEN
                DIM preserveRedim AS _BYTE: preserveRedim = (node.nodeType = PARSER_NODE_TYPE_REDIM_PRESERVE)
                IF preserveRedim THEN
                    PRINT #f, "{ qbx64::Offset __qb64pe_old_count = ";
                    __CodegenCpp_GenArrTotalCount redimSymIdx, f
                    PRINT #f, ";"
                    IF __CodegenCpp_IsBitArraySym(redimSymIdx) THEN
                        PRINT #f, "qbx64::Offset __qb64pe_old_bytes = ";
                        __CodegenCpp_GenBitArrayBytes redimSymIdx, f
                        PRINT #f, ";"
                    END IF
                ELSE
                    IF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "if (" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " != NULL) { __qb64pe_free_qbs_range(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", 0, ";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, "); free(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + "); " + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = NULL; }"
                    ELSEIF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_UDT THEN
                        PRINT #f, "if (u" + node.value + " != NULL) { " + __CodegenCpp_GetUdtArrFreeName(Symbols_Symbols(redimSymIdx).udtName) + "(u" + node.value + ", 0, ";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, "); free(u" + node.value + "); u" + node.value + " = NULL; }"
                    ELSEIF __CodegenCpp_IsBitArraySym(redimSymIdx) THEN
                        PRINT #f, "if (" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " != NULL) { free(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + "); " + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = NULL; }"
                    ELSE
                        PRINT #f, "if (" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " != NULL) { free(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + "); " + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = NULL; }"
                    END IF
                END IF

                DIM rangeIdxR AS LONG: rangeIdxR = node.firstChild
                DIM dimNumR AS LONG: dimNumR = 1
                WHILE rangeIdxR <> 0
                    DIM lowerIdxR AS LONG: lowerIdxR = Parser_Nodes(rangeIdxR).firstChild
                    DIM upperIdxR AS LONG: upperIdxR = Parser_Nodes(lowerIdxR).nextSibling
                    PRINT #f, __CodegenCpp_GetArrLBNameDim(node.value, dimNumR) + " = ";
                    __CodegenCpp_GenerateExpression lowerIdxR, f
                    PRINT #f, ";"
                    PRINT #f, __CodegenCpp_GetArrUBNameDim(node.value, dimNumR) + " = ";
                    __CodegenCpp_GenerateExpression upperIdxR, f
                    PRINT #f, ";"
                    rangeIdxR = Parser_Nodes(rangeIdxR).nextSibling
                    dimNumR = dimNumR + 1
                WEND

                IF preserveRedim THEN
                    PRINT #f, "qbx64::Offset __qb64pe_new_count = ";
                    __CodegenCpp_GenArrTotalCount redimSymIdx, f
                    PRINT #f, ";"
                    IF __CodegenCpp_IsBitArraySym(redimSymIdx) THEN
                        PRINT #f, "qbx64::Offset __qb64pe_new_bytes = ";
                        __CodegenCpp_GenBitArrayBytes redimSymIdx, f
                        PRINT #f, ";"
                        PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = (qbx64::UInt8*)__qb64pe_redim_preserve(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + ", __qb64pe_old_bytes, __qb64pe_new_bytes, 1);"
                    ELSEIF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "if (" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " != NULL && __qb64pe_new_count < __qb64pe_old_count) __qb64pe_free_qbs_range(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", __qb64pe_new_count, __qb64pe_old_count);"
                        PRINT #f, __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = (qbx64::qbs **)__qb64pe_redim_preserve(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", __qb64pe_old_count, __qb64pe_new_count, sizeof(qbx64::qbs *));"
                        PRINT #f, "__qb64pe_init_qbs_array(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", __qb64pe_old_count, __qb64pe_new_count);"
                    ELSEIF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_UDT THEN
                        PRINT #f, "if (u" + node.value + " != NULL && __qb64pe_new_count < __qb64pe_old_count) " + __CodegenCpp_GetUdtArrFreeName(Symbols_Symbols(redimSymIdx).udtName) + "(u" + node.value + ", __qb64pe_new_count, __qb64pe_old_count);"
                        PRINT #f, "u" + node.value + " = (struct_" + Symbols_Symbols(redimSymIdx).udtName + "*)__qb64pe_redim_preserve(u" + node.value + ", __qb64pe_old_count, __qb64pe_new_count, sizeof(struct_" + Symbols_Symbols(redimSymIdx).udtName + "));"
                        PRINT #f, __CodegenCpp_GetUdtArrInitName(Symbols_Symbols(redimSymIdx).udtName) + "(u" + node.value + ", __qb64pe_old_count, __qb64pe_new_count);"
                    ELSE
                        PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = (" + __CodegenCpp_GetStorageCType(Symbols_Symbols(redimSymIdx).dataType) + "*)__qb64pe_redim_preserve(" + __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + ", __qb64pe_old_count, __qb64pe_new_count, sizeof(" + __CodegenCpp_GetStorageCType(Symbols_Symbols(redimSymIdx).dataType) + "));"
                    END IF
                    PRINT #f, "}"
                ELSE
                    IF __CodegenCpp_IsBitArraySym(redimSymIdx) THEN
                        PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = (qbx64::UInt8*)std::calloc((size_t)(";
                        __CodegenCpp_GenBitArrayBytes redimSymIdx, f
                        PRINT #f, "), sizeof(qbx64::UInt8));"
                    ELSEIF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = (qbx64::qbs **)std::calloc((size_t)(";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, "), sizeof(qbx64::qbs *));"
                        PRINT #f, "__qb64pe_init_qbs_array(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", 0, ";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, ");"
                    ELSEIF Symbols_Symbols(redimSymIdx).dataType = SYMBOLS_TYPE_UDT THEN
                        PRINT #f, "u" + node.value + " = (struct_" + Symbols_Symbols(redimSymIdx).udtName + "*)std::calloc((size_t)(";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, "), sizeof(struct_" + Symbols_Symbols(redimSymIdx).udtName + "));"
                        PRINT #f, __CodegenCpp_GetUdtArrInitName(Symbols_Symbols(redimSymIdx).udtName) + "(u" + node.value + ", 0, ";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, ");"
                    ELSE
                        PRINT #f, __CodegenCpp_GetCPrefix(Symbols_Symbols(redimSymIdx).dataType) + node.value + " = (" + __CodegenCpp_GetStorageCType(Symbols_Symbols(redimSymIdx).dataType) + "*)std::calloc((size_t)(";
                        __CodegenCpp_GenArrTotalCount redimSymIdx, f
                        PRINT #f, "), sizeof(" + __CodegenCpp_GetStorageCType(Symbols_Symbols(redimSymIdx).dataType) + "));"
                    END IF
                END IF
            END IF
            
        CASE PARSER_NODE_TYPE_CALL
            DIM callName AS STRING: callName = UCASE$(node.value)
            IF callName = "_MEMFREE" THEN
                DIM memFreeNode AS LONG: memFreeNode = node.firstChild
                IF memFreeNode <> 0 THEN
                    PRINT #f, "sub__memfree((void*)(&";
                    __CodegenCpp_GenerateExpression memFreeNode, f
                    PRINT #f, "));"
                END IF

            ELSEIF callName = CALLNAME_ON_ERROR THEN
                DIM rawOnError AS STRING: rawOnError = node.rawValue
                DIM sepA AS LONG: sepA = INSTR(rawOnError, "|")
                DIM onErrorMode AS STRING
                DIM onErrorLabel AS STRING
                DIM onErrorId AS LONG

                IF sepA > 0 THEN
                    onErrorMode = LEFT$(rawOnError, sepA - 1)
                    DIM restA AS STRING: restA = MID$(rawOnError, sepA + 1)
                    DIM sepB AS LONG: sepB = INSTR(restA, "|")
                    IF sepB > 0 THEN
                        onErrorLabel = LEFT$(restA, sepB - 1)
                        onErrorId = VAL(MID$(restA, sepB + 1))
                    ELSE
                        onErrorLabel = restA
                    END IF
                ELSE
                    onErrorMode = rawOnError
                END IF

                SELECT CASE onErrorMode
                    CASE "CLEAR"
                        PRINT #f, "qbx64::error_goto_line=0;"
                        PRINT #f, "qbx64::qbs_set(qbx64::error_handler_history, qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_QUOTE + ", 0));"
                        PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"

                    CASE "SET"
                        IF onErrorId <= 0 THEN onErrorId = 0
                        PRINT #f, "qbx64::error_goto_line=" + _TRIM$(STR$(onErrorId)) + ";"

                    CASE "NEW"
                        PRINT #f, "qbx64::qbs_set(qbx64::error_handler_history, qbx64::qbs_add(qbx64::qbs_add(qbx64::qbs_str((int32)(qbx64::error_goto_line)), qbx64::qbs_new_txt_len(" + _CHR_QUOTE + "|" + _CHR_QUOTE + ", 1)), qbx64::error_handler_history));"
                        PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
                        IF onErrorId <= 0 THEN onErrorId = 0
                        PRINT #f, "qbx64::error_goto_line=" + _TRIM$(STR$(onErrorId)) + ";"

                    CASE "LAST"
                        PRINT #f, "qbx64::error_goto_line = qbr(qbx64::qbs_val<qbx64::Int64>(qbx64::error_handler_history));"
                        PRINT #f, "qbx64::qbs_set(qbx64::error_handler_history, qbx64::func_mid(qbx64::error_handler_history, func_instr(NULL, qbx64::error_handler_history, qbx64::qbs_new_txt_len(" + _CHR_QUOTE + "|" + _CHR_QUOTE + ", 1), 0) + 1 , NULL, 0));"
                        PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"

                    CASE ELSE
                        Logger_Error "Unhandled ON ERROR mode: " + onErrorMode
                END SELECT

            ELSEIF callName = CALLNAME_RESUME THEN
                DIM rawResume AS STRING: rawResume = node.rawValue
                DIM sepR AS LONG: sepR = INSTR(rawResume, "|")
                DIM resumeMode AS STRING
                DIM resumeLabel AS STRING

                IF sepR > 0 THEN
                    resumeMode = LEFT$(rawResume, sepR - 1)
                    resumeLabel = MID$(rawResume, sepR + 1)
                ELSE
                    resumeMode = rawResume
                END IF

                SELECT CASE resumeMode
                    CASE "NEXT"
                        PRINT #f, "if (!qbx64::error_handling){qbx64::error(20);}else{qbx64::error_handling=0; error_err=0; return;}"

                    CASE "RETRY"
                        PRINT #f, "if (!qbx64::error_handling){qbx64::error(20);}else{qbx64::error_retry=1; qbx64::qbevent=1; qbx64::error_handling=0; error_err=0; return;}"

                    CASE "LABEL"
                        PRINT #f, "if (!qbx64::error_handling){qbx64::error(20);}else{qbx64::error_handling=0; error_err=0; goto " + __CodegenCpp_GetLabelCName(resumeLabel) + ";}"

                    CASE ELSE
                        Logger_Error "Unhandled RESUME mode: " + resumeMode
                END SELECT

            ELSEIF callName = CALLNAME_PALETTE THEN
                DIM palettePassed AS LONG: palettePassed = VAL(node.rawValue)
                DIM paletteAttrNode AS LONG: paletteAttrNode = node.firstChild
                DIM paletteColorNode AS LONG
                IF paletteAttrNode <> 0 THEN paletteColorNode = Parser_Nodes(paletteAttrNode).nextSibling

                IF palettePassed = 0 THEN
                    PRINT #f, "qbg_palette(NULL,NULL,0);"
                ELSE
                    PRINT #f, "qbg_palette(";
                    __CodegenCpp_GenerateExpression paletteAttrNode, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression paletteColorNode, f
                    PRINT #f, ",1);"
                END IF

            ELSEIF callName = CALLNAME_PALETTE_USING THEN
                DIM paletteBits AS LONG: paletteBits = VAL(node.rawValue)
                DIM paletteArrayNode AS LONG: paletteArrayNode = node.firstChild
                DIM paletteSymIdx AS LONG: paletteSymIdx = __CodegenCpp_GetArraySymbolIdx(paletteArrayNode)
                DIM paletteInfoName AS STRING: paletteInfoName = "__qb64pe_palette_using_info_" + _TRIM$(STR$(nodeIdx))

                PRINT #f, "byte_element_struct " + paletteInfoName + ";"
                PRINT #f, "sub_paletteusing(byte_element((qbx64::UInt64)(";
                __CodegenCpp_GenerateAddressOf paletteArrayNode, f
                PRINT #f, "), (qbx64::Int32)(";

                IF paletteSymIdx <> 0 _ANDALSO Parser_Nodes(paletteArrayNode).nodeType = PARSER_NODE_TYPE_ARRAY_ACCESS _ANDALSO Parser_Nodes(paletteArrayNode).firstChild <> 0 THEN
                    PRINT #f, "((qbx64::Offset)((";
                    __CodegenCpp_GenArrTotalCount paletteSymIdx, f
                    PRINT #f, ") - (";
                    __CodegenCpp_GenArrLinIndex paletteSymIdx, Parser_Nodes(paletteArrayNode).firstChild, f
                    PRINT #f, ")) * (" + __CodegenCpp_GetArrElemSizeExpr(paletteSymIdx) + "))";
                ELSE
                    __CodegenCpp_GenerateNodeSizeOf paletteArrayNode, f
                END IF

                PRINT #f, "), &" + paletteInfoName + "), " + _TRIM$(STR$(paletteBits)) + ");"

            ELSEIF callName = CALLNAME_GRAPHICS_GET THEN
                DIM graphicsGetX1Node AS LONG: graphicsGetX1Node = node.firstChild
                DIM graphicsGetY1Node AS LONG
                DIM graphicsGetX2Node AS LONG
                DIM graphicsGetY2Node AS LONG
                DIM graphicsGetTargetNode AS LONG
                DIM graphicsGetMaskNode AS LONG
                DIM graphicsGetPassed AS LONG: graphicsGetPassed = VAL(node.rawValue)

                IF graphicsGetX1Node <> 0 THEN graphicsGetY1Node = Parser_Nodes(graphicsGetX1Node).nextSibling
                IF graphicsGetY1Node <> 0 THEN graphicsGetX2Node = Parser_Nodes(graphicsGetY1Node).nextSibling
                IF graphicsGetX2Node <> 0 THEN graphicsGetY2Node = Parser_Nodes(graphicsGetX2Node).nextSibling
                IF graphicsGetY2Node <> 0 THEN graphicsGetTargetNode = Parser_Nodes(graphicsGetY2Node).nextSibling
                IF graphicsGetTargetNode <> 0 THEN graphicsGetMaskNode = Parser_Nodes(graphicsGetTargetNode).nextSibling

                IF graphicsGetX1Node <> 0 _ANDALSO graphicsGetY1Node <> 0 _ANDALSO graphicsGetX2Node <> 0 _ANDALSO graphicsGetY2Node <> 0 _ANDALSO graphicsGetTargetNode <> 0 THEN
                    DIM graphicsGetInfoName AS STRING: graphicsGetInfoName = "__qb64pe_graphics_get_info_" + _TRIM$(STR$(nodeIdx))
                    IF graphicsGetMaskNode <> 0 THEN graphicsGetPassed = graphicsGetPassed + 4
                    PRINT #f, "byte_element_struct " + graphicsGetInfoName + ";"
                    PRINT #f, "sub_graphics_get(";
                    __CodegenCpp_GenerateExpression graphicsGetX1Node, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression graphicsGetY1Node, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression graphicsGetX2Node, f
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression graphicsGetY2Node, f
                    PRINT #f, ", byte_element((qbx64::UInt64)(";
                    __CodegenCpp_GenerateAddressOf graphicsGetTargetNode, f
                    PRINT #f, "), (qbx64::Int32)(";
                    __CodegenCpp_GenerateNodeSizeOf graphicsGetTargetNode, f
                    PRINT #f, "), &" + graphicsGetInfoName + "), ";
                    IF graphicsGetMaskNode <> 0 THEN
                        __CodegenCpp_GenerateExpression graphicsGetMaskNode, f
                    ELSE
                        PRINT #f, "0"
                    END IF
                    PRINT #f, ", " + _TRIM$(STR$(graphicsGetPassed)) + ");"
                END IF
            ELSEIF callName = CALLNAME_GRAPHICS_LINE THEN
                DIM lineX1Node AS LONG: lineX1Node = node.firstChild
                DIM lineY1Node AS LONG
                DIM lineX2Node AS LONG
                DIM lineY2Node AS LONG
                DIM lineColorNode AS LONG
                DIM lineBfNode AS LONG
                DIM lineStyleNode AS LONG
                DIM linePassed AS LONG: linePassed = VAL(node.rawValue)

                IF lineX1Node <> 0 THEN lineY1Node = Parser_Nodes(lineX1Node).nextSibling
                IF lineY1Node <> 0 THEN lineX2Node = Parser_Nodes(lineY1Node).nextSibling
                IF lineX2Node <> 0 THEN lineY2Node = Parser_Nodes(lineX2Node).nextSibling
                IF lineY2Node <> 0 THEN lineColorNode = Parser_Nodes(lineY2Node).nextSibling
                IF lineColorNode <> 0 THEN lineBfNode = Parser_Nodes(lineColorNode).nextSibling
                IF lineBfNode <> 0 THEN lineStyleNode = Parser_Nodes(lineBfNode).nextSibling

                IF lineX1Node <> 0 _ANDALSO lineY1Node <> 0 _ANDALSO lineX2Node <> 0 _ANDALSO lineY2Node <> 0 _ANDALSO lineColorNode <> 0 _ANDALSO lineBfNode <> 0 _ANDALSO lineStyleNode <> 0 THEN
                    PRINT #f, "sub_line((float)(";
                    __CodegenCpp_GenerateExpression lineX1Node, f
                    PRINT #f, "), (float)(";
                    __CodegenCpp_GenerateExpression lineY1Node, f
                    PRINT #f, "), (float)(";
                    __CodegenCpp_GenerateExpression lineX2Node, f
                    PRINT #f, "), (float)(";
                    __CodegenCpp_GenerateExpression lineY2Node, f
                    PRINT #f, "), (qbx64::UInt32)(";
                    __CodegenCpp_GenerateExpression lineColorNode, f
                    PRINT #f, "), (qbx64::Int32)(";
                    __CodegenCpp_GenerateExpression lineBfNode, f
                    PRINT #f, "), (qbx64::UInt32)(";
                    __CodegenCpp_GenerateExpression lineStyleNode, f
                    PRINT #f, "), " + _TRIM$(STR$(linePassed)) + ");"
                END IF
            ELSEIF callName = CALLNAME_GRAPHICS_PSET _ORELSE callName = CALLNAME_GRAPHICS_PRESET THEN
                DIM psetXNode AS LONG: psetXNode = node.firstChild
                DIM psetYNode AS LONG
                DIM psetColorNode AS LONG
                DIM psetPassed AS LONG: psetPassed = VAL(node.rawValue)

                IF psetXNode <> 0 THEN psetYNode = Parser_Nodes(psetXNode).nextSibling
                IF psetYNode <> 0 THEN psetColorNode = Parser_Nodes(psetYNode).nextSibling

                IF psetXNode <> 0 _ANDALSO psetYNode <> 0 _ANDALSO psetColorNode <> 0 THEN
                    DIM psetSubName AS STRING: psetSubName = _IIF(callName = CALLNAME_GRAPHICS_PSET, "sub_pset", "sub_preset")
                    PRINT #f, psetSubName + "((float)(";
                    __CodegenCpp_GenerateExpression psetXNode, f
                    PRINT #f, "), (float)(";
                    __CodegenCpp_GenerateExpression psetYNode, f
                    PRINT #f, "), (qbx64::UInt32)(";
                    __CodegenCpp_GenerateExpression psetColorNode, f
                    PRINT #f, "), " + _TRIM$(STR$(psetPassed)) + ");"
                END IF
            ELSEIF callName = CALLNAME_GRAPHICS_DRAW THEN
                DIM drawStrNode AS LONG: drawStrNode = node.firstChild
                IF drawStrNode <> 0 THEN
                    PRINT #f, "sub_draw(";
                    __CodegenCpp_GenerateExpression drawStrNode, f
                    PRINT #f, ");"
                END IF
            ELSEIF callName = CALLNAME_LINE_INPUT THEN
                DIM lineFirstNode AS LONG: lineFirstNode = node.firstChild
                DIM linePromptNode AS LONG
                DIM lineVarNode AS LONG: lineVarNode = lineFirstNode
                DIM lineNewlineFlag AS LONG: lineNewlineFlag = VAL(node.rawValue)

                IF lineFirstNode <> 0 _ANDALSO Parser_Nodes(lineFirstNode).nodeType = PARSER_NODE_TYPE_STRING_LITERAL THEN
                    linePromptNode = lineFirstNode
                    lineVarNode = Parser_Nodes(lineFirstNode).nextSibling
                END IF

                IF linePromptNode <> 0 THEN
                    PRINT #f, "qbx64::qbs_print(";
                    __CodegenCpp_GenerateExpression linePromptNode, f
                    PRINT #f, ", 0);"
                END IF

                IF lineVarNode <> 0 THEN
                    DIM fixedLineLen AS LONG: fixedLineLen = __CodegenCpp_GetFixedStrLen(lineVarNode)
                    PRINT #f, "qbx64::qbs_input_variabletypes[1]=" + _TRIM$(STR$(__CODEGENCPP_INPUTFLAG_ISSTRING + __CODEGENCPP_INPUTFLAG_LINEINPUT)) + ";"
                    PRINT #f, "qbx64::qbs_input_variableoffsets[1]=";
                    IF fixedLineLen > 0 THEN
                        PRINT #f, "__qb64pe_ensure_fixed_string_target(";
                        __CodegenCpp_GenerateLValueAddress lineVarNode, f
                        PRINT #f, ", " + _TRIM$(STR$(fixedLineLen)) + ");"
                    ELSE
                        PRINT #f, "__qb64pe_ensure_string_target(";
                        __CodegenCpp_GenerateLValueAddress lineVarNode, f
                        PRINT #f, ");"
                    END IF
                    PRINT #f, "qbx64::qbs_input(1, " + _TRIM$(STR$(lineNewlineFlag)) + ");"
                    PRINT #f, "if (qbx64::stop_program) end();"
                    PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
                END IF
            ELSEIF callName = CALLNAME_FILE_LINE_INPUT_STRING THEN
                DIM fileLineFileNode AS LONG: fileLineFileNode = node.firstChild
                DIM fileLineVarNode AS LONG
                IF fileLineFileNode <> 0 THEN fileLineVarNode = Parser_Nodes(fileLineFileNode).nextSibling

                IF fileLineFileNode <> 0 _ANDALSO fileLineVarNode <> 0 THEN
                    DIM fixedFileLineLen AS LONG: fixedFileLineLen = __CodegenCpp_GetFixedStrLen(fileLineVarNode)
                    PRINT #f, "sub_file_line_input_string((qbx64::Int32)(";
                    __CodegenCpp_GenerateExpression fileLineFileNode, f
                    PRINT #f, "), (qbx64::qbs *)(";
                    IF fixedFileLineLen > 0 THEN
                        PRINT #f, "__qb64pe_ensure_fixed_string_target(";
                        __CodegenCpp_GenerateLValueAddress fileLineVarNode, f
                        PRINT #f, ", " + _TRIM$(STR$(fixedFileLineLen)) + ")";
                    ELSE
                        PRINT #f, "__qb64pe_ensure_string_target(";
                        __CodegenCpp_GenerateLValueAddress fileLineVarNode, f
                        PRINT #f, ")";
                    END IF
                    PRINT #f, "));"
                END IF
            ELSEIF callName = CALLNAME_GRAPHICS_CIRCLE THEN
                DIM circleXNode AS LONG: circleXNode = node.firstChild
                DIM circleYNode AS LONG
                DIM circleRNode AS LONG
                DIM circleColorNode AS LONG
                DIM circleStartNode AS LONG
                DIM circleEndNode AS LONG
                DIM circleAspectNode AS LONG
                DIM circlePassed AS LONG: circlePassed = VAL(node.rawValue)

                IF circleXNode <> 0 THEN circleYNode = Parser_Nodes(circleXNode).nextSibling
                IF circleYNode <> 0 THEN circleRNode = Parser_Nodes(circleYNode).nextSibling
                IF circleRNode <> 0 THEN circleColorNode = Parser_Nodes(circleRNode).nextSibling
                IF circleColorNode <> 0 THEN circleStartNode = Parser_Nodes(circleColorNode).nextSibling
                IF circleStartNode <> 0 THEN circleEndNode = Parser_Nodes(circleStartNode).nextSibling
                IF circleEndNode <> 0 THEN circleAspectNode = Parser_Nodes(circleEndNode).nextSibling

                IF circleXNode <> 0 _ANDALSO circleYNode <> 0 _ANDALSO circleRNode <> 0 _ANDALSO circleColorNode <> 0 _ANDALSO circleStartNode <> 0 _ANDALSO circleEndNode <> 0 _ANDALSO circleAspectNode <> 0 THEN
                    PRINT #f, "sub_circle((double)(";
                    __CodegenCpp_GenerateExpression circleXNode, f
                    PRINT #f, "), (double)(";
                    __CodegenCpp_GenerateExpression circleYNode, f
                    PRINT #f, "), (double)(";
                    __CodegenCpp_GenerateExpression circleRNode, f
                    PRINT #f, "), (qbx64::UInt32)(";
                    __CodegenCpp_GenerateExpression circleColorNode, f
                    PRINT #f, "), (double)(";
                    __CodegenCpp_GenerateExpression circleStartNode, f
                    PRINT #f, "), (double)(";
                    __CodegenCpp_GenerateExpression circleEndNode, f
                    PRINT #f, "), (double)(";
                    __CodegenCpp_GenerateExpression circleAspectNode, f
                    PRINT #f, "), " + _TRIM$(STR$(circlePassed)) + ");"
                END IF
            ELSEIF callName = "_LIMIT" THEN
                DIM limitNode AS LONG: limitNode = node.firstChild
                IF limitNode <> 0 THEN
                    PRINT #f, "sub__limit(";
                    __CodegenCpp_GenerateExpression limitNode, f
                    PRINT #f, ");"
                END IF
            ELSEIF callName = "_DELAY" THEN
                DIM delayNode AS LONG: delayNode = node.firstChild
                IF delayNode <> 0 THEN
                    PRINT #f, "sub__delay(";
                    __CodegenCpp_GenerateExpression delayNode, f
                    PRINT #f, ");"
                END IF
            ELSEIF callName = "OUT" THEN
                DIM outPortNode AS LONG: outPortNode = node.firstChild
                DIM outValueNode AS LONG
                IF outPortNode <> 0 THEN outValueNode = Parser_Nodes(outPortNode).nextSibling
                IF outPortNode <> 0 _ANDALSO outValueNode <> 0 THEN
                    PRINT #f, "sub_out((qbx64::Int32)(";
                    __CodegenCpp_GenerateExpression outPortNode, f
                    PRINT #f, "), (qbx64::Int32)(";
                    __CodegenCpp_GenerateExpression outValueNode, f
                    PRINT #f, "));"
                END IF
            ELSEIF callName = "_BLEND" _ORELSE callName = "_DONTBLEND" THEN
                DIM blendTargetNode AS LONG: blendTargetNode = node.firstChild
                DIM blendSubName AS STRING: blendSubName = _IIF(callName = "_BLEND", "sub__blend", "sub__dontblend")
                PRINT #f, blendSubName + "(";
                IF blendTargetNode <> 0 THEN
                    __CodegenCpp_GenerateExpression blendTargetNode, f
                    PRINT #f, ", 1);"
                ELSE
                    PRINT #f, "0, 0);"
                END IF
            ELSEIF callName = "_MEMPUT" THEN
                DIM memPutNode AS LONG: memPutNode = node.firstChild
                DIM memPutOffsetNode AS LONG
                DIM memPutValueNode AS LONG
                IF memPutNode <> 0 THEN memPutOffsetNode = Parser_Nodes(memPutNode).nextSibling
                IF memPutOffsetNode <> 0 THEN memPutValueNode = Parser_Nodes(memPutOffsetNode).nextSibling

                IF memPutNode <> 0 _ANDALSO memPutOffsetNode <> 0 _ANDALSO memPutValueNode <> 0 THEN
                    DIM memPutType AS LONG: memPutType = __CodegenCpp_GetNodeType(memPutValueNode)
                    DIM memPutUDT AS STRING: memPutUDT = __CodegenCpp_GetNodeUDTName(memPutValueNode)
                    IF memPutType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "__qb64pe_memput_string(&";
                        __CodegenCpp_GenerateExpression memPutNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memPutOffsetNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memPutValueNode, f
                        PRINT #f, ");"
                    ELSE
                        PRINT #f, "{";
                        IF memPutType = SYMBOLS_TYPE_UDT THEN
                            PRINT #f, "struct_" + memPutUDT + " __qb64pe_memput_value = ";
                        ELSE
                            PRINT #f, __CodegenCpp_GetNodeValueCType(memPutValueNode) + " __qb64pe_memput_value = ";
                        END IF
                        __CodegenCpp_GenerateExpression memPutValueNode, f
                        PRINT #f, "; __qb64pe_memput(&";
                        __CodegenCpp_GenerateExpression memPutNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memPutOffsetNode, f
                        PRINT #f, ", (void*)(&__qb64pe_memput_value), (qbx64::Offset)sizeof(__qb64pe_memput_value)); }"
                    END IF
                END IF
            ELSEIF callName = "_MEMGET" THEN
                DIM memGetNode AS LONG: memGetNode = node.firstChild
                DIM memGetOffsetNode AS LONG
                DIM memGetValueNode AS LONG
                IF memGetNode <> 0 THEN memGetOffsetNode = Parser_Nodes(memGetNode).nextSibling
                IF memGetOffsetNode <> 0 THEN memGetValueNode = Parser_Nodes(memGetOffsetNode).nextSibling

                IF memGetNode <> 0 _ANDALSO memGetOffsetNode <> 0 _ANDALSO memGetValueNode <> 0 THEN
                    IF __CodegenCpp_GetNodeType(memGetValueNode) = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "__qb64pe_memget_string(&";
                        __CodegenCpp_GenerateExpression memGetNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memGetOffsetNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memGetValueNode, f
                        PRINT #f, ");"
                    ELSE
                        PRINT #f, "__qb64pe_memget(&";
                        __CodegenCpp_GenerateExpression memGetNode, f
                        PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression memGetOffsetNode, f
                        PRINT #f, ", (void*)(&";
                        __CodegenCpp_GenerateExpression memGetValueNode, f
                        PRINT #f, "), (qbx64::Offset)sizeof(";
                        __CodegenCpp_GenerateExpression memGetValueNode, f
                        PRINT #f, "));"
                    END IF
                END IF
            ELSE
                PRINT #f, __CodegenCpp_GetGeneratedSubName(node.value) + "(";
                DIM procNodeIdxStmt AS LONG: procNodeIdxStmt = __CodegenCpp_GetProcedureNode(node.value)
                IF procNodeIdxStmt <> 0 THEN
                    __CodegenCpp_GenerateUserCallArguments node.value, node.firstChild, f
                ELSE
                    DIM arg AS LONG: arg = node.firstChild
                    DIM firstArg AS _BYTE: firstArg = _TRUE
                    WHILE arg <> 0
                        IF NOT firstArg THEN PRINT #f, ", ";
                        __CodegenCpp_GenerateExpression arg, f
                        firstArg = _FALSE
                        arg = Parser_Nodes(arg).nextSibling
                    WEND
                END IF
                PRINT #f, ");"
            END IF
            
        CASE PARSER_NODE_TYPE_IF
            PRINT #f, "if (";
            __CodegenCpp_GenerateExpression node.firstChild, f
            PRINT #f, ") {"
            
            DIM thenBlockIdx AS LONG: thenBlockIdx = Parser_Nodes(node.firstChild).nextSibling
            __CodegenCpp_GenerateNode thenBlockIdx, f
            
            PRINT #f, "}"
            DIM elseBlockIdx AS LONG: elseBlockIdx = Parser_Nodes(thenBlockIdx).nextSibling
            IF elseBlockIdx <> 0 THEN
                PRINT #f, " else {"
                __CodegenCpp_GenerateNode elseBlockIdx, f
                PRINT #f, "}"
            END IF
            
        CASE PARSER_NODE_TYPE_FOR
            ' FOR var = start TO end
            DIM loopVar AS STRING: loopVar = node.value
            DIM loopVarType AS LONG: loopVarType = SYMBOLS_TYPE_SINGLE
            DIM symIdxFor AS LONG: symIdxFor = Symbols_GetIdx(loopVar)
            IF symIdxFor <> 0 THEN loopVarType = Symbols_Symbols(symIdxFor).dataType
            DIM varPrefix AS STRING: varPrefix = __CodegenCpp_GetCPrefix(loopVarType)
            
            DIM startExpr AS LONG: startExpr = node.firstChild
            DIM endExpr AS LONG: endExpr = Parser_Nodes(startExpr).nextSibling
            DIM bodyBlock AS LONG: bodyBlock = Parser_Nodes(endExpr).nextSibling
            DIM forExitLabel AS STRING: forExitLabel = __CodegenCpp_NewLoopExitLabel("FOR")
            
            PRINT #f, varPrefix + loopVar + " = ";
            __CodegenCpp_GenerateExpression startExpr, f
            PRINT #f, ";"
            PRINT #f, "while (" + varPrefix + loopVar + " <= (";
            __CodegenCpp_GenerateExpression endExpr, f
            PRINT #f, ")) {"
            PRINT #f, "do {"
            __CodegenCpp_PushLoopExit "FOR", forExitLabel
            
            __CodegenCpp_GenerateNode bodyBlock, f
            __CodegenCpp_PopLoopExit
            
            PRINT #f, "if (qbx64::is_error_pending()) break;"
            PRINT #f, varPrefix + loopVar + "++;"
            PRINT #f, "if (!qbx64::qbevent) break;"
            PRINT #f, "qbx64::evnt(" + _TRIM$(STR$(node.lineNumber)) + ", 0, " + _CHR_QUOTE + node.fileName + _CHR_QUOTE + ");"
            PRINT #f, "} while (0);"
            PRINT #f, "if (qbx64::is_error_pending()) break;"
            PRINT #f, "}"
            PRINT #f, forExitLabel + ":;"

        CASE PARSER_NODE_TYPE_SELECT
            PRINT #f, "{"
            DIM selType AS _BYTE: selType = __CodegenCpp_GetNodeType(node.firstChild)
            IF selType = SYMBOLS_TYPE_STRING THEN
                PRINT #f, "qbx64::qbs *__switch_val = ";
            ELSE
                PRINT #f, "qbx64::Int32 __switch_val = ";
            END IF
            __CodegenCpp_GenerateExpression node.firstChild, f
            PRINT #f, ";"
            
            DIM cNode AS LONG: cNode = Parser_Nodes(node.firstChild).nextSibling
            DIM firstCase AS _BYTE: firstCase = _TRUE
            
            WHILE cNode <> 0
                IF Parser_Nodes(cNode).value = "ELSE" THEN
                    PRINT #f, "else {"
                    __CodegenCpp_GenerateNode Parser_Nodes(cNode).firstChild, f
                    PRINT #f, "}"
                ELSE
                    IF firstCase THEN
                        PRINT #f, "if (";
                    ELSE
                        PRINT #f, "else if (";
                    END IF
                    
                    ' Iterate case conditions
                    DIM condNode AS LONG: condNode = Parser_Nodes(cNode).firstChild
                    DIM cBlock AS LONG: cBlock = 0
                    DIM condCount AS LONG: condCount = 0
                    WHILE condNode <> 0
                        IF Parser_Nodes(condNode).nodeType = PARSER_NODE_TYPE_BLOCK THEN
                            cBlock = condNode
                            EXIT WHILE
                        END IF
                        
                        IF condCount > 0 THEN PRINT #f, " || ";
                        PRINT #f, "(";
                        
                        IF Parser_Nodes(condNode).nodeType = PARSER_NODE_TYPE_RANGE THEN
                            DIM r1 AS LONG: r1 = Parser_Nodes(condNode).firstChild
                            DIM r2 AS LONG: r2 = Parser_Nodes(r1).nextSibling
                            IF selType = SYMBOLS_TYPE_STRING THEN
                                PRINT #f, "qbx64::qbs_greaterorequal(__switch_val, ";
                                __CodegenCpp_GenerateExpression r1, f
                                PRINT #f, ") && qbx64::qbs_lessorequal(__switch_val, ";
                                __CodegenCpp_GenerateExpression r2, f
                                PRINT #f, ")";
                            ELSE
                                PRINT #f, "__switch_val >= (";
                                __CodegenCpp_GenerateExpression r1, f
                                PRINT #f, ") && __switch_val <= (";
                                __CodegenCpp_GenerateExpression r2, f
                                PRINT #f, ")";
                            END IF
                        ELSEIF Parser_Nodes(condNode).nodeType = PARSER_NODE_TYPE_CASE_IS THEN
                            DIM isOpStr AS STRING: isOpStr = Parser_Nodes(condNode).value
                            IF isOpStr = "=" THEN isOpStr = "=="
                            IF isOpStr = "<>" THEN isOpStr = "!="
                            
                            IF selType = SYMBOLS_TYPE_STRING THEN
                                DIM qbsIsFunc AS STRING
                                SELECT CASE isOpStr
                                    CASE "==": qbsIsFunc = "qbx64::qbs_equal"
                                    CASE "!=": qbsIsFunc = "qbx64::qbs_notequal"
                                    CASE "<": qbsIsFunc = "qbx64::qbs_lessthan"
                                    CASE ">": qbsIsFunc = "qbx64::qbs_greaterthan"
                                    CASE "<=": qbsIsFunc = "qbx64::qbs_lessorequal"
                                    CASE ">=": qbsIsFunc = "qbx64::qbs_greaterorequal"
                                END SELECT
                                PRINT #f, qbsIsFunc + "(__switch_val, ";
                                __CodegenCpp_GenerateExpression Parser_Nodes(condNode).firstChild, f
                                PRINT #f, ")";
                            ELSE
                                PRINT #f, "__switch_val " + isOpStr + " (";
                                __CodegenCpp_GenerateExpression Parser_Nodes(condNode).firstChild, f
                                PRINT #f, ")";
                            END IF
                        ELSE
                            ' Exact match
                            IF selType = SYMBOLS_TYPE_STRING THEN
                                PRINT #f, "qbx64::qbs_equal(__switch_val, ";
                                __CodegenCpp_GenerateExpression condNode, f
                                PRINT #f, ")";
                            ELSE
                                PRINT #f, "__switch_val == (";
                                __CodegenCpp_GenerateExpression condNode, f
                                PRINT #f, ")";
                            END IF
                        END IF
                        
                        PRINT #f, ")";
                        condCount = condCount + 1
                        condNode = Parser_Nodes(condNode).nextSibling
                    WEND
                    PRINT #f, ") {"
                    IF cBlock <> 0 THEN __CodegenCpp_GenerateNode cBlock, f
                    PRINT #f, "}"
                    firstCase = _FALSE
                END IF
                
                cNode = Parser_Nodes(cNode).nextSibling
            WEND
            
            PRINT #f, "}"

        CASE PARSER_NODE_TYPE_WHILE
            PRINT #f, "while ((";
            __CodegenCpp_GenerateExpression node.firstChild, f
            PRINT #f, ")!=0) {"
            PRINT #f, "do {"
            
            DIM wBlockIdx AS LONG: wBlockIdx = Parser_Nodes(node.firstChild).nextSibling
            __CodegenCpp_GenerateNode wBlockIdx, f
            
            PRINT #f, "if (qbx64::is_error_pending()) break;"
            PRINT #f, "if (!qbx64::qbevent) break;"
            PRINT #f, "qbx64::evnt(" + _TRIM$(STR$(node.lineNumber)) + ", 0, " + _CHR_QUOTE + node.fileName + _CHR_QUOTE + ");"
            PRINT #f, "} while (0);"
            PRINT #f, "if (qbx64::is_error_pending()) break;"
            PRINT #f, "}"

        CASE PARSER_NODE_TYPE_DO
            DIM doBlockIdx AS LONG
            DIM doCondIdx AS LONG
            DIM doExitLabel AS STRING: doExitLabel = __CodegenCpp_NewLoopExitLabel("DO")
            
            IF LEFT$(node.value, 3) = "PRE" _ANDALSO node.value <> "PRE_" THEN
                doCondIdx = node.firstChild
                doBlockIdx = Parser_Nodes(doCondIdx).nextSibling
            ELSE
                doBlockIdx = node.firstChild
                doCondIdx = Parser_Nodes(doBlockIdx).nextSibling
            END IF
            
            IF node.value = "PRE_WHILE" THEN
                PRINT #f, "while ((";
                __CodegenCpp_GenerateExpression doCondIdx, f
                PRINT #f, ")!=0) {"
            ELSEIF node.value = "PRE_UNTIL" THEN
                PRINT #f, "while (!((";
                __CodegenCpp_GenerateExpression doCondIdx, f
                PRINT #f, ")!=0)) {"
            ELSE
                PRINT #f, "do {"
            END IF
            
            PRINT #f, "do {"
            __CodegenCpp_PushLoopExit "DO", doExitLabel
            __CodegenCpp_GenerateNode doBlockIdx, f
            __CodegenCpp_PopLoopExit
            PRINT #f, "if (qbx64::is_error_pending()) break;"
            PRINT #f, "if (!qbx64::qbevent) break;"
            PRINT #f, "qbx64::evnt(" + _TRIM$(STR$(node.lineNumber)) + ", 0, " + _CHR_QUOTE + node.fileName + _CHR_QUOTE + ");"
            PRINT #f, "} while(0);"
            
            IF node.value = "POST_WHILE" THEN
                PRINT #f, "} while ((";
                __CodegenCpp_GenerateExpression doCondIdx, f
                PRINT #f, ")!=0);"
            ELSEIF node.value = "POST_UNTIL" THEN
                PRINT #f, "} while (!((";
                __CodegenCpp_GenerateExpression doCondIdx, f
                PRINT #f, ")!=0));"
            ELSEIF node.value = "PRE_" THEN
                PRINT #f, "} while (1);"
            ELSE
                PRINT #f, "}"
            END IF
            PRINT #f, doExitLabel + ":;"
            
        CASE PARSER_NODE_TYPE_PRINT
            DIM exprIdx AS LONG: exprIdx = node.firstChild
            IF exprIdx = 0 THEN
                IF node.value = "NEWLINE" THEN
                    PRINT #f, "qbx64::Console::PrintNewline();"
                END IF
            ELSE
                DIM printItemIdx AS LONG
                WHILE exprIdx <> 0
                    printItemIdx = printItemIdx + 1
                    DIM sep AS STRING: sep = __CodegenCpp_GetPrintSep(nodeIdx, printItemIdx)
                    DIM isLast AS _BYTE: isLast = (Parser_Nodes(exprIdx).nextSibling = 0)
                    DIM useNewline AS _BYTE: useNewline = (isLast _ANDALSO node.value = "NEWLINE" _ANDALSO sep <> ";" _ANDALSO sep <> ",")

                    PRINT #f, "qbx64::Console::Print(";
                    __CodegenCpp_GenerateExpression exprIdx, f
                    PRINT #f, ", " + _IIF(useNewline, "true", "false") + ");"

                    IF sep = "," THEN
                        PRINT #f, "qbx64::Console::PrintTab();"
                    END IF

                    exprIdx = Parser_Nodes(exprIdx).nextSibling
                WEND

                ' If we had items but suppressed the final newline because of a trailing separator,
                ' but the node itself expects a newline, we might need a special case here.
                ' However, the logic above handles it via useNewline.
            END IF

        CASE PARSER_NODE_TYPE_PRINT_USING
            __CodegenCpp_GeneratePrintUsingStatement nodeIdx, f

        CASE PARSER_NODE_TYPE_FILE_PRINT_USING
            __CodegenCpp_GenFilePrintUsingStmt nodeIdx, f

        CASE PARSER_NODE_TYPE_WRITE
            DIM writeExprIdx AS LONG: writeExprIdx = node.firstChild
            IF writeExprIdx = 0 THEN
                PRINT #f, "qbx64::qbs_print(qbx64::nothingstring, 1);"
            ELSE
                WHILE writeExprIdx <> 0
                    DIM writeType AS LONG: writeType = __CodegenCpp_GetNodeType(writeExprIdx)
                    IF writeType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "qbx64::qbs_print(__qb64pe_quote_qbs(";
                        __CodegenCpp_GenerateExpression writeExprIdx, f
                        PRINT #f, "), ";
                    ELSE
                        PRINT #f, "qbx64::qbs_print(__qb64pe_write_number_qbs(qbx64::qbs_str(";
                        __CodegenCpp_GenerateExpression writeExprIdx, f
                        PRINT #f, ")), ";
                    END IF

                    IF Parser_Nodes(writeExprIdx).nextSibling = 0 THEN
                        PRINT #f, "1);"
                    ELSE
                        PRINT #f, "0);"
                        PRINT #f, "qbx64::qbs_print(qbx64::qbs_new_txt_len(" + _CHR_QUOTE + _CHR_COMMA + _CHR_QUOTE + ", 1), 0);"
                    END IF
                    writeExprIdx = Parser_Nodes(writeExprIdx).nextSibling
                WEND
            END IF

        CASE PARSER_NODE_TYPE_FILE_PRINT
            DIM fileIdx AS LONG: fileIdx = node.firstChild
            DIM fileExprIdx AS LONG
            IF fileIdx <> 0 THEN fileExprIdx = Parser_Nodes(fileIdx).nextSibling

            IF fileIdx <> 0 THEN
                DIM fileVar AS STRING: fileVar = "__qb64pe_print_file_" + _TRIM$(STR$(nodeIdx))
                PRINT #f, "qbx64::Int32 " + fileVar + " = (qbx64::Int32)(";
                __CodegenCpp_GenerateExpression fileIdx, f
                PRINT #f, ");"

                IF fileExprIdx = 0 THEN
                    IF node.value = "NEWLINE" THEN
                        PRINT #f, "sub_file_print(" + fileVar + ", qbx64::nothingstring, 0, 0, 1);"
                    END IF
                ELSE
                    DIM fileItemIdx AS LONG
                    WHILE fileExprIdx <> 0
                        fileItemIdx = fileItemIdx + 1
                        PRINT #f, "sub_file_print(" + fileVar + ", ";
                        DIM filePrintType AS LONG: filePrintType = __CodegenCpp_GetNodeType(fileExprIdx)
                        IF filePrintType = SYMBOLS_TYPE_STRING THEN
                            __CodegenCpp_GenerateExpression fileExprIdx, f
                            PRINT #f, ", 0"
                        ELSE
                            PRINT #f, "qbx64::qbs_str(";
                            __CodegenCpp_GenerateExpression fileExprIdx, f
                            PRINT #f, ")";
                            PRINT #f, ", 1"
                        END IF
                        PRINT #f, ", " + _IIF(__CodegenCpp_GetPrintSep(nodeIdx, fileItemIdx) = ",", "1", "0") + ", 0);"
                        fileExprIdx = Parser_Nodes(fileExprIdx).nextSibling
                    WEND

                    IF node.value = "NEWLINE" THEN
                        PRINT #f, "sub_file_print(" + fileVar + ", qbx64::nothingstring, 0, 0, 1);"
                    END IF
                END IF
            END IF

        CASE PARSER_NODE_TYPE_OPEN
            DIM openNameIdx AS LONG: openNameIdx = node.firstChild
            DIM openFileIdx AS LONG
            DIM openLenIdx AS LONG

            IF openNameIdx <> 0 THEN
                openFileIdx = Parser_Nodes(openNameIdx).nextSibling
                IF openFileIdx <> 0 THEN openLenIdx = Parser_Nodes(openFileIdx).nextSibling
            END IF

            IF openNameIdx <> 0 _ANDALSO openFileIdx <> 0 THEN
                PRINT #f, "sub_open(";
                __CodegenCpp_GenerateExpression openNameIdx, f
                PRINT #f, ", " + __CodegenCpp_GetOpenModeValue(node.value) + ", 0, 0, ";
                __CodegenCpp_GenerateExpression openFileIdx, f
                IF openLenIdx <> 0 THEN
                    PRINT #f, ", ";
                    __CodegenCpp_GenerateExpression openLenIdx, f
                    PRINT #f, ", 1);"
                ELSE
                    PRINT #f, ", 0, 0);"
                END IF
            END IF

        CASE PARSER_NODE_TYPE_CLOSE
            DIM closeFileIdx AS LONG: closeFileIdx = node.firstChild
            IF closeFileIdx = 0 THEN
                PRINT #f, "sub_close(0, 0);"
            ELSE
                PRINT #f, "sub_close(";
                __CodegenCpp_GenerateExpression closeFileIdx, f
                PRINT #f, ", 1);"
            END IF

        CASE PARSER_NODE_TYPE_GET
            DIM getFileIdx AS LONG: getFileIdx = node.firstChild
            DIM getArg2Idx AS LONG
            DIM getTargetIdx AS LONG

            IF getFileIdx <> 0 THEN getArg2Idx = Parser_Nodes(getFileIdx).nextSibling
            IF getArg2Idx <> 0 THEN getTargetIdx = Parser_Nodes(getArg2Idx).nextSibling

            IF getTargetIdx = 0 THEN
                getTargetIdx = getArg2Idx
                getArg2Idx = 0
            END IF

            IF getFileIdx <> 0 _ANDALSO getTargetIdx <> 0 THEN
                DIM getTargetType AS LONG: getTargetType = __CodegenCpp_GetNodeType(getTargetIdx)
                IF getTargetType = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, "sub_get2(";
                    __CodegenCpp_GenerateExpression getFileIdx, f
                    IF getArg2Idx <> 0 THEN
                        PRINT #f, ", (qbx64::Int64)(";
                        __CodegenCpp_GenerateExpression getArg2Idx, f
                        PRINT #f, "), ";
                    ELSE
                        PRINT #f, ", NULL, ";
                    END IF
                    __CodegenCpp_GenerateExpression getTargetIdx, f
                    PRINT #f, ", " + _TRIM$(STR$(_IIF(getArg2Idx <> 0, 1, 0))) + ");"
                ELSE
                    DIM getByteElementInfo AS STRING: getByteElementInfo = "__qb64pe_get_info_" + _TRIM$(STR$(nodeIdx))
                    PRINT #f, "byte_element_struct " + getByteElementInfo + ";"
                    PRINT #f, "sub_get(";
                    __CodegenCpp_GenerateExpression getFileIdx, f
                    IF getArg2Idx <> 0 THEN
                        PRINT #f, ", (qbx64::Int64)(";
                        __CodegenCpp_GenerateExpression getArg2Idx, f
                        PRINT #f, "), ";
                    ELSE
                        PRINT #f, ", NULL, ";
                    END IF
                    PRINT #f, "byte_element((qbx64::UInt64)(";
                    __CodegenCpp_GenerateAddressOf getTargetIdx, f
                    PRINT #f, "), (qbx64::Int32)(";
                    __CodegenCpp_GenerateNodeSizeOf getTargetIdx, f
                    PRINT #f, "), &" + getByteElementInfo + "), " + _TRIM$(STR$(_IIF(getArg2Idx <> 0, 1, 0))) + ");"
                END IF
            END IF

        CASE PARSER_NODE_TYPE_LABEL
            PRINT #f, __CodegenCpp_GetLabelCName(node.value) + ":;"
            IF __CodegenCpp_IsDigitString(node.value) THEN
                PRINT #f, "last_line=" + node.value + ";"
            END IF
            PRINT #f, "if(qbx64::qbevent){qbx64::evnt(" + _TRIM$(STR$(node.lineNumber)) + ", 0, " + _CHR_QUOTE + __CodegenCpp_EscapeString(node.fileName) + _CHR_QUOTE + ");r=0;}"

        CASE PARSER_NODE_TYPE_GOTO
            PRINT #f, "goto " + __CodegenCpp_GetLabelCName(node.value) + ";"

        CASE PARSER_NODE_TYPE_GOSUB
            DIM gosubId AS LONG: gosubId = VAL(node.rawValue)
            PRINT #f, "if (next_return_point >= return_points) more_return_points();"
            PRINT #f, "return_point[next_return_point++] = " + _TRIM$(STR$(gosubId)) + ";"
            PRINT #f, "goto " + __CodegenCpp_GetLabelCName(node.value) + ";"
            PRINT #f, __CodegenCpp_GetGosubReturnLabel(gosubId) + ":;"

        CASE PARSER_NODE_TYPE_RETURN
            PRINT #f, "if (!next_return_point) qbx64::error(3);"
            IF LEN(node.value) > 0 THEN
                PRINT #f, "else { --next_return_point; goto " + __CodegenCpp_GetLabelCName(node.value) + "; }"
            ELSE
                PRINT #f, "else switch(return_point[--next_return_point]) {"
                DIM gosubIdx AS LONG
                FOR gosubIdx = 1 TO __CodegenCpp_GosubCount
                    PRINT #f, "case " + _TRIM$(STR$(__CodegenCpp_GosubIds(gosubIdx))) + ": goto " + __CodegenCpp_GetGosubReturnLabel(__CodegenCpp_GosubIds(gosubIdx)) + ";"
                NEXT
                PRINT #f, "default: qbx64::error(3); break;"
                PRINT #f, "}"
            END IF

        CASE PARSER_NODE_TYPE_RESTORE
            IF LEN(node.value) > 0 THEN
                PRINT #f, "qbx64::DataStore::Restore(" + __CodegenCpp_GetDataAtLabelVar(node.value) + ");"
            ELSE
                PRINT #f, "qbx64::DataStore::Restore(0);"
            END IF

        CASE PARSER_NODE_TYPE_READ
            DIM readTargetIdx AS LONG: readTargetIdx = node.firstChild
            WHILE readTargetIdx <> 0
                DIM readType AS LONG: readType = __CodegenCpp_GetNodeType(readTargetIdx)
                DIM readFixedLen AS LONG: readFixedLen = __CodegenCpp_GetFixedStrLen(readTargetIdx)

                IF readType = SYMBOLS_TYPE_STRING THEN
                    IF readFixedLen > 0 THEN
                        PRINT #f, "qbx64::qbs_set(qbx64::__qb64pe_ensure_fixed_string_target(";
                        __CodegenCpp_GenerateLValueAddress readTargetIdx, f
                        PRINT #f, ", " + _TRIM$(STR$(readFixedLen)) + "), qbx64::DataStore::Read<qbx64::qbs*>());"
                    ELSE
                        PRINT #f, "qbx64::qbs_set(qbx64::__qb64pe_ensure_string_target(";
                        __CodegenCpp_GenerateLValueAddress readTargetIdx, f
                        PRINT #f, "), qbx64::DataStore::Read<qbx64::qbs*>());"
                    END IF
                ELSE
                    __CodegenCpp_GenerateExpression readTargetIdx, f
                    PRINT #f, " = (" + __CodegenCpp_GetCType(readType) + ")qbx64::DataStore::Read<" + __CodegenCpp_GetCType(readType) + ">();"
                END IF

                readTargetIdx = Parser_Nodes(readTargetIdx).nextSibling
            WEND

        CASE PARSER_NODE_TYPE_DATA
            ' Compile-time only

        CASE PARSER_NODE_TYPE_INPUT
            DIM promptIdx AS LONG: promptIdx = node.firstChild
            DIM inputVarIdx AS LONG: inputVarIdx = promptIdx
            DIM inputVarCount AS LONG

            IF promptIdx <> 0 _ANDALSO Parser_Nodes(promptIdx).nodeType = PARSER_NODE_TYPE_STRING_LITERAL THEN
                inputVarIdx = Parser_Nodes(promptIdx).nextSibling
                PRINT #f, "qbx64::qbs_print(";
                __CodegenCpp_GenerateExpression promptIdx, f
                PRINT #f, ", 0);"
                IF node.rawValue = ";" THEN
                    PRINT #f, "qbx64::qbs_print(qbx64::qbs_new_txt(" + _CHR_QUOTE + "? " + _CHR_QUOTE + "), 0);"
                END IF
            ELSE
                PRINT #f, "qbx64::qbs_print(qbx64::qbs_new_txt(" + _CHR_QUOTE + "? " + _CHR_QUOTE + "), 0);"
            END IF

            WHILE inputVarIdx <> 0
                inputVarCount = inputVarCount + 1
                DIM inputType AS LONG: inputType = __CodegenCpp_GetNodeType(inputVarIdx)
                IF inputType = SYMBOLS_TYPE_STRING THEN
                    DIM fixedInputLength AS LONG: fixedInputLength = __CodegenCpp_GetFixedStrLen(inputVarIdx)
                    PRINT #f, "qbx64::qbs_input_variabletypes[" + _TRIM$(STR$(inputVarCount)) + "]=" + _TRIM$(STR$(__CODEGENCPP_INPUTFLAG_ISSTRING)) + ";"
                    PRINT #f, "qbx64::qbs_input_variableoffsets[" + _TRIM$(STR$(inputVarCount)) + "]=";
                    IF fixedInputLength > 0 THEN
                        PRINT #f, "__qb64pe_ensure_fixed_string_target(";
                        __CodegenCpp_GenerateLValueAddress inputVarIdx, f
                        PRINT #f, ", " + _TRIM$(STR$(fixedInputLength)) + ");"
                    ELSE
                        PRINT #f, "__qb64pe_ensure_string_target(";
                        __CodegenCpp_GenerateLValueAddress inputVarIdx, f
                        PRINT #f, ");"
                    END IF
                ELSE
                    PRINT #f, "qbx64::qbs_input_variabletypes[" + _TRIM$(STR$(inputVarCount)) + "]=" + __CodegenCpp_GetInputTypeFlags(inputType) + ";"
                    PRINT #f, "qbx64::qbs_input_variableoffsets[" + _TRIM$(STR$(inputVarCount)) + "]=";
                    __CodegenCpp_GenerateLValueAddress inputVarIdx, f
                    PRINT #f, ";"
                END IF
                inputVarIdx = Parser_Nodes(inputVarIdx).nextSibling
            WEND

            PRINT #f, "qbx64::qbs_input(" + _TRIM$(STR$(inputVarCount)) + ", " + node.value + ");"
            PRINT #f, "if (qbx64::stop_program) end();"
            PRINT #f, "qbx64::qbs_cleanup(qbx64::qbs_tmp_base, 0);"
            
        CASE PARSER_NODE_TYPE_END
            IF node.firstChild <> 0 THEN
                PRINT #f, "qbx64::exit_code=(qbx64::Int64)(";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ");"
            END IF
            PRINT #f, "qbx64::sub_end();"
            
        CASE PARSER_NODE_TYPE_SYSTEM
            IF node.firstChild <> 0 THEN
                PRINT #f, "qbx64::exit_code=(qbx64::Int64)(";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ");"
            END IF
            PRINT #f, "if (qbx64::sub_gl_called) qbx64::error(271);"
            PRINT #f, "qbx64::close_program=1;"
            PRINT #f, "qbx64::sub_end();"

        CASE PARSER_NODE_TYPE_EXIT
            SELECT CASE node.value
                CASE "SUB", "FUNCTION"
                    PRINT #f, "goto exit_subfunc;"
                CASE "DO", "FOR"
                    DIM loopExitLabel AS STRING: loopExitLabel = __CodegenCpp_GetLoopExitLabel(node.value)
                    IF LEN(loopExitLabel) > 0 THEN
                        PRINT #f, "goto " + loopExitLabel + ";"
                    ELSE
                        Logger_Error "Missing loop exit label for EXIT " + node.value
                    END IF
            END SELECT
            
        CASE PARSER_NODE_TYPE_CONST
            ' Initialize string constants in main.txt
            DIM dtC AS _BYTE: dtC = __CodegenCpp_GetNodeType(node.firstChild)
            IF dtC = SYMBOLS_TYPE_STRING THEN
                PRINT #f, "s" + node.value + " = ";
                __CodegenCpp_GenerateExpression node.firstChild, f
                PRINT #f, ";"
            END IF
            
        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            ' Handled in procedures pass
            
        CASE PARSER_NODE_TYPE_TYPE_DEF
            ' Handled in globals pass
    END SELECT
END SUB

SUB __CodegenCpp_GenerateGlobals (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK, PARSER_NODE_TYPE_IF, PARSER_NODE_TYPE_FOR, PARSER_NODE_TYPE_WHILE, PARSER_NODE_TYPE_DO, PARSER_NODE_TYPE_SELECT, PARSER_NODE_TYPE_CASE
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                __CodegenCpp_GenerateGlobals child, f
                child = Parser_Nodes(child).nextSibling
            WEND
            
        CASE PARSER_NODE_TYPE_TYPE_DEF
            PRINT #f, "struct struct_" + node.value + " {"
            DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(node.value)
            IF uIdx <> 0 THEN
                DIM i AS LONG
                FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
                    IF Symbols_UDTMembers(i).dataType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + Symbols_UDTMembers(i).name;
                        IF Symbols_UDTMembers(i).isArray THEN
                            __CodegenCpp_GenDeclArrDims Symbols_UDTMembers(i).arrayRangeNode, f
                        END IF
                        PRINT #f, ";"
                    ELSEIF Symbols_UDTMembers(i).dataType = SYMBOLS_TYPE_UDT THEN
                        PRINT #f, "struct struct_" + Symbols_UDTMembers(i).udtName + " " + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + Symbols_UDTMembers(i).name;
                        IF Symbols_UDTMembers(i).isArray THEN
                            __CodegenCpp_GenDeclArrDims Symbols_UDTMembers(i).arrayRangeNode, f
                        END IF
                        PRINT #f, ";"
                    ELSE
                        PRINT #f, __CodegenCpp_GetCType(Symbols_UDTMembers(i).dataType) + " " + __CodegenCpp_GetCPrefix(Symbols_UDTMembers(i).dataType) + Symbols_UDTMembers(i).name;
                        IF Symbols_UDTMembers(i).isArray THEN
                            __CodegenCpp_GenDeclArrDims Symbols_UDTMembers(i).arrayRangeNode, f
                        END IF
                        PRINT #f, ";"
                    END IF
                NEXT
            END IF
            PRINT #f, "};"

        CASE PARSER_NODE_TYPE_CONST
            DIM constSymIdx AS LONG: constSymIdx = Symbols_GetIdx(node.value)
            IF constSymIdx <> 0 _ANDALSO Symbols_Symbols(constSymIdx).isShared THEN
                DIM dt AS _BYTE: dt = __CodegenCpp_GetNodeType(node.firstChild)
                IF dt = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = NULL;"
                ELSE
                    PRINT #f, "static const qbx64::" + __CodegenCpp_GetCType(dt) + " " + __CodegenCpp_GetCPrefix(dt) + node.value + " = ";
                    __CodegenCpp_GenerateExpression node.firstChild, f
                    PRINT #f, ";"
                END IF
            END IF
            
        CASE PARSER_NODE_TYPE_DIM
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            DIM hasInitAssign AS _BYTE: hasInitAssign = __CodegenCpp_DimHasFollowingInitAssign(nodeIdx)
            IF Symbols_Symbols(symIdx).isShared THEN
                IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value;
                    IF node.firstChild <> 0 THEN
                        __CodegenCpp_GenDeclArrDims node.firstChild, f
                        PRINT #f, " = {};"
                    ELSEIF hasInitAssign THEN
                        PRINT #f, ";"
                    ELSE
                        PRINT #f, " = qbx64::nothingstring;"
                    END IF
                ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT THEN
                    PRINT #f, "struct struct_" + Symbols_Symbols(symIdx).udtName + " " + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_UDT) + node.value;
                    IF node.firstChild <> 0 THEN
                        __CodegenCpp_GenDeclArrDims node.firstChild, f
                    END IF
                    PRINT #f, " = {};"
                ELSE
                    PRINT #f, __CodegenCpp_GetCType(Symbols_Symbols(symIdx).dataType) + " " + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdx).dataType) + node.value;
                    IF __CodegenCpp_IsBitArraySym(symIdx) THEN
                        PRINT #f, "[";
                        __CodegenCpp_GenBitArrayBytes symIdx, f
                        PRINT #f, "] = {0}";
                    ELSEIF node.firstChild <> 0 THEN
                        __CodegenCpp_GenDeclArrDims node.firstChild, f
                        IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_MEM THEN
                            PRINT #f, " = {}";
                        ELSE
                            PRINT #f, " = {0}";
                        END IF
                    ELSEIF hasInitAssign _ANDALSO Symbols_Symbols(symIdx).dataType <> SYMBOLS_TYPE_MEM THEN
                        PRINT #f, ";"
                    ELSE
                        IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_MEM THEN
                            PRINT #f, " = {}";
                        ELSE
                            PRINT #f, " = 0";
                        END IF
                    END IF
                    PRINT #f, ";"
                END IF
            END IF

        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            DIM procChild AS LONG: procChild = node.firstChild
            WHILE procChild <> 0
                __CodegenCpp_GenerateGlobals procChild, f
                procChild = Parser_Nodes(procChild).nextSibling
            WEND
    END SELECT
END SUB

SUB __CodegenCpp_GenerateDataPopulator (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    
    IF node.nodeType = PARSER_NODE_TYPE_DATA THEN
        DIM fieldIdx AS LONG: fieldIdx = node.firstChild
        WHILE fieldIdx <> 0
            DIM fieldText AS STRING: fieldText = Parser_Nodes(fieldIdx).value
            IF LEFT$(fieldText, 1) = CHR$(34) AND RIGHT$(fieldText, 1) = CHR$(34) THEN
                ' Quoted string
                PRINT #f, "qbx64::DataStore::Add(qbx64::qbs_new_txt(" + fieldText + "));"
            ELSEIF __CodegenCpp_IsDigitString(fieldText) THEN
                ' Number
                IF INSTR(fieldText, ".") > 0 OR INSTR(UCASE$(fieldText), "E") > 0 THEN
                    PRINT #f, "qbx64::DataStore::Add((double)" + fieldText + ");"
                ELSE
                    PRINT #f, "qbx64::DataStore::Add((qbx64::Int64)" + fieldText + ");"
                END IF
            ELSE
                ' Unquoted string
                PRINT #f, "qbx64::DataStore::Add(qbx64::qbs_new_txt(" + CHR$(34) + __CodegenCpp_EscapeString(fieldText) + CHR$(34) + "));"
            END IF
            fieldIdx = Parser_Nodes(fieldIdx).nextSibling
        WEND
    ELSE
        DIM child AS LONG: child = node.firstChild
        WHILE child <> 0
            __CodegenCpp_GenerateDataPopulator child, f
            child = Parser_Nodes(child).nextSibling
        WEND
    END IF
END SUB

SUB __CodegenCpp_GenerateGlobalInitializers (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)

    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK, PARSER_NODE_TYPE_IF, PARSER_NODE_TYPE_FOR, PARSER_NODE_TYPE_WHILE, PARSER_NODE_TYPE_DO, PARSER_NODE_TYPE_SELECT, PARSER_NODE_TYPE_CASE
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                __CodegenCpp_GenerateGlobalInitializers child, f
                child = Parser_Nodes(child).nextSibling
            WEND

        CASE PARSER_NODE_TYPE_DIM
            DIM symIdx AS LONG: symIdx = Symbols_GetIdx(node.value)
            DIM hasInitAssign AS _BYTE: hasInitAssign = __CodegenCpp_DimHasFollowingInitAssign(nodeIdx)
            IF symIdx <> 0 _ANDALSO Symbols_Symbols(symIdx).isShared THEN
                IF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_STRING THEN
                    IF Symbols_Symbols(symIdx).isArray THEN
                        IF NOT Symbols_Symbols(symIdx).isDynamicArray THEN
                            IF Symbols_Symbols(symIdx).fixedStringLength > 0 THEN
                                PRINT #f, "for (qbx64::Offset __qb64pe_global_idx = 0; __qb64pe_global_idx < ";
                                __CodegenCpp_GenArrTotalCount symIdx, f
                                PRINT #f, "; ++__qb64pe_global_idx) {"
                                PRINT #f, "__qb64pe_init_fixed(&" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + "[__qb64pe_global_idx], " + _TRIM$(STR$(Symbols_Symbols(symIdx).fixedStringLength)) + ");"
                                PRINT #f, "}"
                            ELSE
                                PRINT #f, "__qb64pe_init_qbs_array(" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", 0, ";
                                __CodegenCpp_GenArrTotalCount symIdx, f
                                PRINT #f, ");"
                            END IF
                        END IF
                    ELSEIF NOT hasInitAssign THEN
                        IF Symbols_Symbols(symIdx).fixedStringLength > 0 THEN
                            PRINT #f, "__qb64pe_init_fixed(&" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + ", " + _TRIM$(STR$(Symbols_Symbols(symIdx).fixedStringLength)) + ");"
                        ELSE
                            PRINT #f, "if (" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " == NULL) " + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + node.value + " = qbx64::qbs_new(0, 0);"
                        END IF
                    END IF
                ELSEIF Symbols_Symbols(symIdx).dataType = SYMBOLS_TYPE_UDT _ANDALSO NOT Symbols_Symbols(symIdx).isDynamicArray THEN
                    IF Symbols_Symbols(symIdx).isArray THEN
                        PRINT #f, __CodegenCpp_GetUdtArrInitName(Symbols_Symbols(symIdx).udtName) + "(u" + node.value + ", 0, ";
                        __CodegenCpp_GenArrTotalCount symIdx, f
                        PRINT #f, ");"
                    ELSE
                        PRINT #f, __CodegenCpp_GetUdtInitName(Symbols_Symbols(symIdx).udtName) + "(&u" + node.value + ");"
                    END IF
                END IF
            END IF

        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            DIM procChild AS LONG: procChild = node.firstChild
            WHILE procChild <> 0
                __CodegenCpp_GenerateGlobalInitializers procChild, f
                procChild = Parser_Nodes(procChild).nextSibling
            WEND
    END SELECT
END SUB

SUB __CodegenCpp_GenerateProcedures (nodeIdx AS LONG, f AS LONG)
    IF nodeIdx = 0 THEN EXIT SUB
    DIM node AS Parser_Node: node = Parser_Nodes(nodeIdx)
    
    SELECT CASE node.nodeType
        CASE PARSER_NODE_TYPE_PROGRAM, PARSER_NODE_TYPE_BLOCK
            DIM child AS LONG: child = node.firstChild
            WHILE child <> 0
                __CodegenCpp_GenerateProcedures child, f
                child = Parser_Nodes(child).nextSibling
            WEND
            
        CASE PARSER_NODE_TYPE_FUNCTION, PARSER_NODE_TYPE_SUB
            DIM isFunc AS _BYTE: isFunc = (node.nodeType = PARSER_NODE_TYPE_FUNCTION)
            DIM funcType AS LONG: funcType = SYMBOLS_TYPE_LONG
            DIM symIdxF AS LONG
            IF isFunc THEN
                symIdxF = Symbols_GetIdx(node.value)
                IF symIdxF <> 0 THEN funcType = Symbols_Symbols(symIdxF).dataType
                IF symIdxF <> 0 THEN
                    PRINT #f, __CodegenCpp_GetSymbolStorageCType(symIdxF) + " " + __CodegenCpp_GetGeneratedFuncName(node.value) + "(";
                ELSE
                    PRINT #f, __CodegenCpp_GetStorageCType(funcType) + " " + __CodegenCpp_GetGeneratedFuncName(node.value) + "(";
                END IF
            ELSE
                PRINT #f, "void " + __CodegenCpp_GetGeneratedSubName(node.value) + "(";
            END IF
            
            ' Params
            DIM p AS LONG: p = node.firstChild
            DIM firstParam AS _BYTE: firstParam = _TRUE
            WHILE p <> 0 _ANDALSO Parser_Nodes(p).nodeType = PARSER_NODE_TYPE_PARAM
                IF NOT firstParam THEN PRINT #f, ", ";
                DIM symIdxP AS LONG: symIdxP = Symbols_GetIdx(Parser_Nodes(p).value)
                IF symIdxP <> 0 _ANDALSO Symbols_Symbols(symIdxP).isArrayParameter THEN
                    IF Symbols_Symbols(symIdxP).dataType = SYMBOLS_TYPE_STRING THEN
                        PRINT #f, "qbx64::qbs **" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + Parser_Nodes(p).value;
                    ELSEIF Symbols_Symbols(symIdxP).dataType = SYMBOLS_TYPE_UDT THEN
                        PRINT #f, "struct_" + Symbols_Symbols(symIdxP).udtName + " *u" + Parser_Nodes(p).value;
                    ELSE
                        PRINT #f, __CodegenCpp_GetSymbolStorageCType(symIdxP) + " *" + __CodegenCpp_GetCPrefix(Symbols_Symbols(symIdxP).dataType) + Parser_Nodes(p).value;
                    END IF
                    PRINT #f, ", qbx64::Offset " + __CodegenCpp_GetArrayLowerBoundName(Parser_Nodes(p).value) + ", qbx64::Offset " + __CodegenCpp_GetArrayUpperBoundName(Parser_Nodes(p).value);
                ELSEIF symIdxP <> 0 _ANDALSO Symbols_Symbols(symIdxP).dataType = SYMBOLS_TYPE_STRING THEN
                    PRINT #f, "qbx64::qbs *" + __CodegenCpp_GetCPrefix(SYMBOLS_TYPE_STRING) + Parser_Nodes(p).value;
                ELSEIF symIdxP <> 0 _ANDALSO Symbols_Symbols(symIdxP).dataType = SYMBOLS_TYPE_UDT THEN
                    PRINT #f, "struct_" + Symbols_Symbols(symIdxP).udtName + " &u" + Parser_Nodes(p).value;
                ELSE
                    DIM pType AS LONG: pType = SYMBOLS_TYPE_LONG
                    IF symIdxP <> 0 THEN pType = Symbols_Symbols(symIdxP).dataType
                    IF symIdxP <> 0 THEN
                        PRINT #f, __CodegenCpp_GetSymbolStorageCType(symIdxP) + " " + __CodegenCpp_GetCPrefix(pType) + Parser_Nodes(p).value;
                    ELSE
                        PRINT #f, __CodegenCpp_GetStorageCType(pType) + " " + __CodegenCpp_GetCPrefix(pType) + Parser_Nodes(p).value;
                    END IF
                END IF
                firstParam = _FALSE
                p = Parser_Nodes(p).nextSibling
            WEND
            PRINT #f, ") {"
            PRINT #f, "qbx64::Int32 qbs_tmp_base = qbx64::qbs_tmp_list_nexti;"
            PRINT #f, "qbx64::UInt8 *tmp_mem_static_pointer = qbx64::mem_static_pointer;"
            PRINT #f, "qbx64::Int32 tmp_cmem_sp = qbx64::cmem_sp;"
            PRINT #f, "qbx64::mem_lock *sf_mem_lock;"
            PRINT #f, "qbx64::new_mem_lock();"
            PRINT #f, "sf_mem_lock = qbx64::mem_lock_tmp;"
            PRINT #f, "sf_mem_lock->type = 3;"
            __CodegenCpp_GenerateStringParamTemps nodeIdx, f
            
            IF isFunc THEN
                DIM funcResultName AS STRING: funcResultName = __CodegenCpp_GetFunctionResultName(node.value)
                IF funcType = SYMBOLS_TYPE_MEM THEN
                    PRINT #f, __CodegenCpp_GetStorageCType(funcType) + " " + __CodegenCpp_GetCPrefix(funcType) + funcResultName + " = {};"
                ELSE
                    IF symIdxF <> 0 THEN
                        PRINT #f, __CodegenCpp_GetSymbolStorageCType(symIdxF) + " " + __CodegenCpp_GetCPrefix(funcType) + funcResultName + " = 0;"
                    ELSE
                        PRINT #f, __CodegenCpp_GetStorageCType(funcType) + " " + __CodegenCpp_GetCPrefix(funcType) + funcResultName + " = 0;"
                    END IF
                END IF
            END IF

            __CodegenCpp_ResetLocalDeclState
            __CodegenCpp_ResetLoopExitState
            __CodegenCpp_ResetGosubState
            __CodegenCpp_CollectGosubIds p, _TRUE
            __CodegenCpp_GenerateLocalDecls p, f, _TRUE
            __CodegenCpp_GenStrParamTempInits nodeIdx, f
            PRINT #f, "if (qbx64::is_error_pending()) goto exit_subfunc;"
            
            ' Body (p is now the block node)
            __CodegenCpp_GenerateNode p, f
            PRINT #f, "exit_subfunc:;"
            IF isFunc _ANDALSO funcType = SYMBOLS_TYPE_STRING THEN
                __CodegenCpp_GenerateLocalStringCleanup p, funcResultName, f
            ELSE
                __CodegenCpp_GenerateLocalStringCleanup p, "", f
            END IF
            __CodegenCpp_GenStrParamTempCleanup nodeIdx, f
            PRINT #f, "qbx64::free_mem_lock(sf_mem_lock);"
            PRINT #f, "if ((tmp_mem_static_pointer >= qbx64::mem_static) && (tmp_mem_static_pointer <= qbx64::mem_static_limit)) qbx64::mem_static_pointer = tmp_mem_static_pointer; else qbx64::mem_static_pointer = qbx64::mem_static;"
            PRINT #f, "qbx64::cmem_sp = tmp_cmem_sp;"
            
            IF isFunc THEN
                PRINT #f, "return " + __CodegenCpp_GetCPrefix(funcType) + __CodegenCpp_GetFunctionResultName(node.value) + ";"
            END IF
            PRINT #f, "}"
    END SELECT
END SUB

SUB __CodegenCpp_GenerateMainErrCode (f AS LONG)
    PRINT #f, "if (!qbx64::error_handler_history) qbx64::error_handler_history = qbx64::qbs_new(0, 0);"
    PRINT #f, "if (qbx64::error_occurred){ qbx64::error_occurred=0;"

    DIM i AS LONG
    FOR i = 1 TO __CodegenCpp_ErrorHandlerCount
        IF LEN(__CodegenCpp_ErrorHandlerLabelNames(i)) > 0 THEN
            PRINT #f, "if (qbx64::error_goto_line==" + _TRIM$(STR$(__CodegenCpp_ErrorHandlerIds(i))) + "){qbx64::error_handling=1; goto " + __CodegenCpp_GetLabelCName(__CodegenCpp_ErrorHandlerLabelNames(i)) + ";}"
        END IF
    NEXT

    PRINT #f, "std::exit(99);"
    PRINT #f, "}"
END SUB

SUB CodegenCpp_Process
    Logger_Info "CodegenCpp_Process"

    DIM sourceDir AS STRING: sourceDir = __CLI_GetDirectoryPath(CLI_SourceFile)
    DIM randomName AS STRING: randomName = __CodegenCpp_GetRandomName
    CodegenCpp_GeneratedFile = sourceDir + randomName + ".cpp"
    Logger_Info "Generating C++ to: " + CodegenCpp_GeneratedFile

    DIM consoleEnabled AS LONG: consoleEnabled = _IIF(__Preprocessor_ConsoleMode > 0, 1, 0)
    DIM consoleOnly AS _BYTE: consoleOnly = (__Preprocessor_ConsoleMode = 2)
    DIM screenHideStartup AS LONG: screenHideStartup = _IIF(__Preprocessor_ScreenHide, 1, 0)
    DIM assertsEnabled AS LONG: assertsEnabled = _IIF(__Preprocessor_Asserts, 1, 0)
    DIM compilerVersion AS STRING: compilerVersion = Version_GetValue
    IF LEN(compilerVersion) = 0 THEN compilerVersion = VERSION_BASE

    __CodegenCpp_ResetErrorHandlerState
    __CodegenCpp_AssignErrorHandlerIds Parser_ASTRoot

    __CodegenCpp_BuildDataTables Parser_ASTRoot

    DIM f AS LONG: f = FREEFILE
    OPEN CodegenCpp_GeneratedFile FOR OUTPUT AS #f

    PRINT #f, "// Generated by QBX64 Compiler"
    PRINT #f, "#include " + CHR$(34) + "qbx64.hpp" + CHR$(34)
    PRINT #f, "#include " + CHR$(34) + "qbx_string.hpp" + CHR$(34)
    PRINT #f, "#include " + CHR$(34) + "qbx_console.hpp" + CHR$(34)
    PRINT #f, ""

    PRINT #f, "qbx64::Int32 console=" + _TRIM$(STR$(consoleEnabled)) + ";"
    PRINT #f, "qbx64::Int32 screen_hide_startup=" + _TRIM$(STR$(screenHideStartup)) + ";"
    PRINT #f, "qbx64::Int32 asserts=" + _TRIM$(STR$(assertsEnabled)) + ";"
    PRINT #f, "qbx64::Int32 vwatch=0;"
    __CodegenCpp_WriteDataInitializers f
    PRINT #f, "static inline qbx64::mem_block __qb64pe_make_mem_block(qbx64::Offset offset, qbx64::Offset size, qbx64::Int32 type, qbx64::Offset elementsize) { qbx64::mem_block block = qbx64::func__mem_at_offset(offset, size); block.type = type; block.elementsize = elementsize; return block; }"
    PRINT #f, "static inline void __qb64pe_memput(qbx64::mem_block *blk, qbx64::Offset off, void *src, qbx64::Offset bytes) { void *dst = qbx64::func__memget(blk, off, bytes); if (dst != NULL) std::memcpy(dst, src, bytes); }"
    PRINT #f, "static inline void __qb64pe_memget(qbx64::mem_block *blk, qbx64::Offset off, void *dst, qbx64::Offset bytes) { void *src = qbx64::func__memget(blk, off, bytes); if (src != NULL) std::memcpy(dst, src, bytes); }"
    PRINT #f, "static inline void __qb64pe_memput_string(qbx64::mem_block *blk, qbx64::Offset off, qbx64::qbs *src) { if (src != NULL) { qbx64::Offset bytes = qbx64::qbs_len(src); void *dst = qbx64::func__memget(blk, off, bytes); if (dst != NULL && bytes > 0) std::memcpy(dst, src->chr, bytes); } }"
    PRINT #f, "static inline void __qb64pe_memget_string(qbx64::mem_block *blk, qbx64::Offset off, qbx64::qbs *dst) { if (dst != NULL) { qbx64::Offset bytes = qbx64::qbs_len(dst); void *src = qbx64::func__memget(blk, off, bytes); if (src != NULL && bytes > 0) std::memcpy(dst->chr, src, bytes); } }"
    PRINT #f, "static inline void __qb64pe_assign_string(qbx64::qbs **target, qbx64::qbs *source) { if (target == NULL) return; if (*target == NULL || *target == qbx64::nothingstring) *target = qbx64::qbs_new(0, 0); qbx64::qbs_set(*target, source != NULL ? source : qbx64::nothingstring); }"
    PRINT #f, "static inline void __qb64pe_init_fixed(qbx64::qbs **target, qbx64::Int32 length) { if (target == NULL) return; if (*target == NULL || *target == qbx64::nothingstring) { *target = qbx64::qbs_new(length, 0); (*target)->fixed = 1; } }"
    PRINT #f, "static inline void __qb64pe_assign_fixed(qbx64::qbs **target, qbx64::Int32 length, qbx64::qbs *source) { __qb64pe_init_fixed(target, length); qbx64::qbs_set(*target, source != NULL ? source : qbx64::nothingstring); }"
    PRINT #f, "static inline qbx64::qbs *__qb64pe_ensure_string_target(qbx64::qbs **target) { if (target == NULL) return qbx64::nothingstring; if (*target == NULL || *target == qbx64::nothingstring) *target = qbx64::qbs_new(0, 0); return *target; }"
    PRINT #f, "static inline qbx64::qbs *__qb64pe_ensure_fixed_string_target(qbx64::qbs **target, qbx64::Int32 length) { __qb64pe_init_fixed(target, length); return target != NULL ? *target : qbx64::nothingstring; }"
    PRINT #f, "static inline void __qb64pe_init_qbs_array(qbx64::qbs **values, qbx64::Offset start, qbx64::Offset count) { if (values == NULL) return; for (qbx64::Offset i = start; i < count; ++i) values[i] = qbx64::nothingstring; }"
    PRINT #f, "static inline void __qb64pe_free_qbs_range(qbx64::qbs **values, qbx64::Offset start, qbx64::Offset count) { if (values == NULL) return; for (qbx64::Offset i = start; i < count; ++i) if (values[i] != NULL && values[i] != qbx64::nothingstring) qbx64::qbs_free(values[i]); }"
    PRINT #f, "static inline void *__qb64pe_redim_preserve(void *ptr, qbx64::Offset oldCount, qbx64::Offset newCount, qbx64::Offset elementSize) { if (ptr == NULL) return (void *)std::calloc((size_t)newCount, (size_t)elementSize); void *resized = std::realloc(ptr, (size_t)(newCount * elementSize)); if (resized != NULL && newCount > oldCount) std::memset(((qbx64::UInt8*)resized) + oldCount * elementSize, 0, (size_t)((newCount - oldCount) * elementSize)); return resized; }"
    PRINT #f, "static inline qbx64::Int64 __qb64pe_norm_sbit(qbx64::Int64 value, qbx64::Int32 bits) { if (bits <= 1) return (value & 1ll) ? -1ll : 0ll; if (bits >= 64) return value; qbx64::UInt64 mask = (1ull << bits) - 1ull; qbx64::UInt64 raw = ((qbx64::UInt64)value) & mask; if (raw & (1ull << (bits - 1))) raw |= ~mask; return (qbx64::Int64)raw; }"
    PRINT #f, "static inline qbx64::UInt64 __qb64pe_norm_ubit(qbx64::UInt64 value, qbx64::Int32 bits) { if (bits <= 1) return value & 1ull; if (bits >= 64) return value; return value & ((1ull << bits) - 1ull); }"
    PRINT #f, "static inline qbx64::qbs *__qb64pe_quote_qbs(qbx64::qbs *value) { return qbx64::qbs_add(qbx64::qbs_add(qbx64::qbs_new_txt_len(" + CHR$(34) + CHR$(34) + CHR$(34) + CHR$(34) + ", 1), value), qbx64::qbs_new_txt_len(" + CHR$(34) + CHR$(34) + CHR$(34) + CHR$(34) + ", 1)); }"
    PRINT #f, "static inline qbx64::qbs *__qb64pe_write_number_qbs(qbx64::qbs *value) { return qbx64::qbs_ltrim(value); }"
    PRINT #f, "static inline qbx64::qbs *__qb64pe_print_number_qbs(qbx64::qbs *value) { return qbx64::qbs_add(value, qbx64::qbs_new_txt_len(" + CHR$(34) + " " + CHR$(34) + ", 1)); }"
    PRINT #f, "static inline void __qb64pe_print_console_item(qbx64::qbs *value, qbx64::Int32 useMakeFit) { if (useMakeFit) qbx64::makefit(value); qbx64::qbs_print(value, 0); }"
    PRINT #f, "static inline long double func_sin(long double value) { return std::sin(value); }"
    PRINT #f, "static inline long double func_cos(long double value) { return std::cos(value); }"
    PRINT #f, "static inline long double func_tan(long double value) { return std::tan(value); }"
    PRINT #f, "static inline long double func_atn(long double value) { return std::atan(value); }"

    __CodegenCpp_GenerateGlobals Parser_ASTRoot, f
    __CodegenCpp_GenUdtInitFns f
    __CodegenCpp_GenerateProcedures Parser_ASTRoot, f

    PRINT #f, "extern " + CHR$(34) + "C" + CHR$(34) + " void qbx_main() {"
    PRINT #f, "// Logic starts here"
    __CodegenCpp_GenerateDataPopulator Parser_ASTRoot, f
    IF consoleOnly THEN
        PRINT #f, "qbx64::sub__dest(qbx64::func__console());"
        PRINT #f, "qbx64::sub__source(qbx64::func__console());"
    END IF
    __CodegenCpp_ResetLocalDeclState
    __CodegenCpp_ResetLoopExitState
    __CodegenCpp_ResetGosubState
    __CodegenCpp_CollectGosubIds Parser_ASTRoot, _FALSE
    __CodegenCpp_GenerateLocalDecls Parser_ASTRoot, f, _TRUE
    __CodegenCpp_GenerateGlobalInitializers Parser_ASTRoot, f
    __CodegenCpp_GenerateNode Parser_ASTRoot, f

    PRINT #f, "qbx64::sub_end();"
    PRINT #f, "return;"
    PRINT #f, "}"

    PRINT #f, "qbx64::qbs *func__compdate() {"
    PRINT #f, "return qbx64::qbs_new_txt(__DATE__);"
    PRINT #f, "}"
    PRINT #f, "qbx64::qbs *func__comptime() {"
    PRINT #f, "return qbx64::qbs_new_txt(__TIME__);"
    PRINT #f, "}"
    PRINT #f, "qbx64::qbs *func__compvers() {"
    PRINT #f, "return qbx64::qbs_new_txt(" + CHR$(34) + __CodegenCpp_EscapeString("QBX64 v" + compilerVersion) + CHR$(34) + ");"
    PRINT #f, "}"

    CLOSE #f
END SUB

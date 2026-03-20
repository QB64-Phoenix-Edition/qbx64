$INCLUDEONCE

'$INCLUDE:'../symbols.bi'
'$INCLUDE:'../parser/parser.bi'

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
        CASE SYMBOLS_TYPE_LONG: __CodegenCpp_GetCType = "int32_t"
        CASE SYMBOLS_TYPE_STRING: __CodegenCpp_GetCType = "qbs*"
        CASE SYMBOLS_TYPE_BYTE: __CodegenCpp_GetCType = "int8_t"
        CASE SYMBOLS_TYPE_INTEGER: __CodegenCpp_GetCType = "int16_t"
        CASE SYMBOLS_TYPE_INTEGER64: __CodegenCpp_GetCType = "int64_t"
        CASE SYMBOLS_TYPE_SINGLE: __CodegenCpp_GetCType = "float"
        CASE SYMBOLS_TYPE_DOUBLE: __CodegenCpp_GetCType = "double"
        CASE SYMBOLS_TYPE_FLOAT: __CodegenCpp_GetCType = "long double"
        CASE SYMBOLS_TYPE_UBYTE: __CodegenCpp_GetCType = "uint8_t"
        CASE SYMBOLS_TYPE_UINTEGER: __CodegenCpp_GetCType = "uint16_t"
        CASE SYMBOLS_TYPE_ULONG: __CodegenCpp_GetCType = "uint32_t"
        CASE SYMBOLS_TYPE_UINTEGER64: __CodegenCpp_GetCType = "uint64_t"
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetCType = "intptr_t"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetCType = "uintptr_t"
        CASE SYMBOLS_TYPE_MEM: __CodegenCpp_GetCType = "mem_block"
        CASE SYMBOLS_TYPE_BIT: __CodegenCpp_GetCType = "int64_t"
        CASE SYMBOLS_TYPE_UBIT: __CodegenCpp_GetCType = "uint64_t"
        CASE ELSE: __CodegenCpp_GetCType = "int32_t"
    END SELECT
END FUNCTION

FUNCTION __CodegenCpp_GetStorageCType$ (dataType AS LONG)
    IF dataType = SYMBOLS_TYPE_FLOAT THEN
        __CodegenCpp_GetStorageCType = "__qb64pe_float"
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
        __CodegenCpp_GetBitScalarCType = _IIF(dataType = SYMBOLS_TYPE_UBIT, "uint32_t", "int32_t")
    ELSE
        __CodegenCpp_GetBitScalarCType = _IIF(dataType = SYMBOLS_TYPE_UBIT, "uint64_t", "int64_t")
    END IF
END FUNCTION

FUNCTION __CodegenCpp_GetStorageCTypeEx$ (dataType AS LONG, bitLength AS LONG, useBitArrayStorage AS _BYTE)
    IF dataType = SYMBOLS_TYPE_FLOAT THEN
        __CodegenCpp_GetStorageCTypeEx = "__qb64pe_float"
    ELSEIF Symbols_IsBitType(dataType) THEN
        IF useBitArrayStorage THEN
            __CodegenCpp_GetStorageCTypeEx = "uint8_t"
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
        CASE SYMBOLS_TYPE_LONG: __CodegenCpp_GetCPrefix = "__long_"
        CASE SYMBOLS_TYPE_STRING: __CodegenCpp_GetCPrefix = "__str_"
        CASE SYMBOLS_TYPE_BYTE: __CodegenCpp_GetCPrefix = "__byte_"
        CASE SYMBOLS_TYPE_INTEGER: __CodegenCpp_GetCPrefix = "__int_"
        CASE SYMBOLS_TYPE_INTEGER64: __CodegenCpp_GetCPrefix = "__int64_"
        CASE SYMBOLS_TYPE_SINGLE: __CodegenCpp_GetCPrefix = "__sng_"
        CASE SYMBOLS_TYPE_DOUBLE: __CodegenCpp_GetCPrefix = "__dbl_"
        CASE SYMBOLS_TYPE_FLOAT: __CodegenCpp_GetCPrefix = "__flt_"
        CASE SYMBOLS_TYPE_UBYTE: __CodegenCpp_GetCPrefix = "__ubyte_"
        CASE SYMBOLS_TYPE_UINTEGER: __CodegenCpp_GetCPrefix = "__uint_"
        CASE SYMBOLS_TYPE_ULONG: __CodegenCpp_GetCPrefix = "__ulong_"
        CASE SYMBOLS_TYPE_UINTEGER64: __CodegenCpp_GetCPrefix = "__uint64_"
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetCPrefix = "__offset_"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetCPrefix = "__uoffset_"
        CASE SYMBOLS_TYPE_MEM: __CodegenCpp_GetCPrefix = "__mem_"
        CASE SYMBOLS_TYPE_BIT: __CodegenCpp_GetCPrefix = "__bit_"
        CASE SYMBOLS_TYPE_UBIT: __CodegenCpp_GetCPrefix = "__ubit_"
        CASE SYMBOLS_TYPE_UDT: __CodegenCpp_GetCPrefix = "__udt_"
        CASE ELSE: __CodegenCpp_GetCPrefix = "__long_"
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

SUB __CodegenCpp_WriteDataGlobals (f AS LONG)
    IF __CodegenCpp_DataByteCount = 0 THEN
        PRINT #f, "ptrszint data_size=0;"
        PRINT #f, "uint8 *data=(uint8*)calloc(1,1);"
    ELSE
        PRINT #f, "ptrszint data_size=" + _TRIM$(STR$(__CodegenCpp_DataByteCount)) + ";"
        PRINT #f, "uint8 inline_data[] = {"

        DIM i AS LONG
        DIM bytesOnLine AS LONG
        DIM outLine AS STRING
        FOR i = 1 TO __CodegenCpp_DataByteCount
            outLine = outLine + _TRIM$(STR$(__CodegenCpp_DataBytes(i))) + ","
            bytesOnLine = bytesOnLine + 1
            IF bytesOnLine >= 32 THEN
                PRINT #f, outLine
                outLine = ""
                bytesOnLine = 0
            END IF
        NEXT
        IF LEN(outLine) > 0 THEN PRINT #f, outLine

        PRINT #f, _TRIM$(STR$(__CODEGENCPP_ASCII_NUL)) + " };"
        PRINT #f, "uint8 *data=&inline_data[0];"
    END IF

    DIM j AS LONG
    FOR j = 1 TO __CodegenCpp_DataRestoreLabelCount
        PRINT #f, "ptrszint " + __CodegenCpp_GetDataAtLabelVar(__CodegenCpp_DataRestoreLabelNames(j)) + "=" + _TRIM$(STR$(__CodegenCpp_DataRestoreLabelOffsets(j))) + ";"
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
            __CodegenCpp_GetValTemplateType = "int64_t"
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET
            __CodegenCpp_GetValTemplateType = "uint64_t"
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
            __CodegenCpp_GetPrintUsingCastType = "uint64_t"
        CASE ELSE
            __CodegenCpp_GetPrintUsingCastType = "int64_t"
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
    __CodegenCpp_GetOldStringName = "__qb64pe_oldstr_" + paramName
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
            PRINT #f, "qbs *" + __CodegenCpp_GetOldStringName(Parser_Nodes(paramNodeIdx).value) + " = NULL;"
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
            PRINT #f, "if (__str_" + paramName + " != NULL && (__str_" + paramName + "->tmp || __str_" + paramName + "->fixed || __str_" + paramName + "->readonly)) {"
            PRINT #f, oldStringName + " = __str_" + paramName + ";"
            PRINT #f, "if (" + oldStringName + "->cmem_descriptor) __str_" + paramName + " = qbs_new_cmem(" + oldStringName + "->len, 0); else __str_" + paramName + " = qbs_new(" + oldStringName + "->len, 0);"
            PRINT #f, "memcpy(__str_" + paramName + "->chr, " + oldStringName + "->chr, " + oldStringName + "->len);"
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
            PRINT #f, "if (" + oldStringName + "->fixed) qbs_set(" + oldStringName + ", __str_" + paramName + ");"
            PRINT #f, "qbs_free(__str_" + paramName + ");"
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
            __CodegenCpp_GetConstLiteral = "qbs_new_txt_len(" + _CHR_QUOTE + __CodegenCpp_EscapeString(sym.constStringValue) + _CHR_QUOTE + ", " + _TRIM$(STR$(LEN(sym.constStringValue))) + ")"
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
        CASE SYMBOLS_TYPE_OFFSET: __CodegenCpp_GetMemTypeBits = "(8192 + 128 + (int32_t)sizeof(intptr_t))"
        CASE SYMBOLS_TYPE_UOFFSET: __CodegenCpp_GetMemTypeBits = "(8192 + 128 + 1024 + (int32_t)sizeof(uintptr_t))"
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
        PRINT #f, "((intptr_t)(&";
        __CodegenCpp_GenerateExpression nodeIdx, f
        PRINT #f, "[0]))";
    ELSE
        PRINT #f, "((intptr_t)(&";
        __CodegenCpp_GenerateExpression nodeIdx, f
        PRINT #f, "))";
    END IF
END SUB

SUB __CodegenCpp_GenerateLValueAddress (nodeIdx AS LONG, f AS LONG)
    PRINT #f, "(&";
    __CodegenCpp_GenerateExpression nodeIdx, f
    PRINT #f, ")";
END SUB

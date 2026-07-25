$INCLUDEONCE

' Data types
CONST SYMBOLS_TYPE_UNKNOWN = 0
CONST SYMBOLS_TYPE_LONG = 1
CONST SYMBOLS_TYPE_STRING = 2
CONST SYMBOLS_TYPE_BYTE = 3
CONST SYMBOLS_TYPE_INTEGER = 4
CONST SYMBOLS_TYPE_INTEGER64 = 5
CONST SYMBOLS_TYPE_SINGLE = 6
CONST SYMBOLS_TYPE_DOUBLE = 7
CONST SYMBOLS_TYPE_FLOAT = 8
CONST SYMBOLS_TYPE_UBYTE = 9
CONST SYMBOLS_TYPE_UINTEGER = 10
CONST SYMBOLS_TYPE_ULONG = 11
CONST SYMBOLS_TYPE_UINTEGER64 = 12
CONST SYMBOLS_TYPE_OFFSET = 13
CONST SYMBOLS_TYPE_UOFFSET = 14
CONST SYMBOLS_TYPE_MEM = 15
CONST SYMBOLS_TYPE_BIT = 16
CONST SYMBOLS_TYPE_UBIT = 17
CONST SYMBOLS_TYPE_UDT = 100
CONST __SYMBOLS_DOT_TAG = "__ASCII_CHR_046__"
' TODO: Add more types

TYPE Symbols_Symbol
    name AS STRING
    dataType AS LONG
    udtName AS STRING ' If dataType is UDT
    isConstant AS _BYTE
    isShared AS _BYTE
    bindPlainName AS _BYTE
    isProcedure AS _BYTE
    isArray AS _BYTE
    isDynamicArray AS _BYTE
    isArrayParameter AS _BYTE
    arrayDimensions AS LONG
    arrayRangeNode AS LONG
    arrayLowerBoundNode AS LONG
    arrayUpperBoundNode AS LONG
    fixedStringLength AS LONG
    bitLength AS LONG
    constStringValue AS STRING
    constIntValue AS _INTEGER64
    constUIntValue AS _UNSIGNED _INTEGER64
    constFloatValue AS _FLOAT
    ' TODO: Add scope, offset, etc.
END TYPE

REDIM SHARED Symbols_Symbols(0 TO 0) AS Symbols_Symbol
DIM SHARED Symbols_SymbolCount AS LONG

TYPE Symbols_UDTMember
    name AS STRING
    dataType AS LONG
    udtName AS STRING
    isArray AS _BYTE
    arrayDimensions AS LONG
    arrayRangeNode AS LONG
    fixedStringLength AS LONG
    bitLength AS LONG
END TYPE

TYPE Symbols_UDT
    name AS STRING
    memberStart AS LONG
    memberCount AS LONG
END TYPE

REDIM SHARED Symbols_UDTs(0 TO 0) AS Symbols_UDT
DIM SHARED Symbols_UDTCount AS LONG
REDIM SHARED Symbols_UDTMembers(0 TO 0) AS Symbols_UDTMember
DIM SHARED Symbols_UDTMemberCount AS LONG

SUB Symbols_Reset
    Symbols_SymbolCount = 0
    REDIM Symbols_Symbols(0 TO 1000) AS Symbols_Symbol
    Symbols_UDTCount = 0
    REDIM Symbols_UDTs(0 TO 100) AS Symbols_UDT
    Symbols_UDTMemberCount = 0
    REDIM Symbols_UDTMembers(0 TO 1000) AS Symbols_UDTMember

    DIM memUDTIdx AS LONG: memUDTIdx = Symbols_AddUDT("__MEM")
    Symbols_AddUDTMember memUDTIdx, "OFFSET", SYMBOLS_TYPE_OFFSET, "", _FALSE, 0, 0, 0
    Symbols_AddUDTMember memUDTIdx, "SIZE", SYMBOLS_TYPE_OFFSET, "", _FALSE, 0, 0, 0
    Symbols_AddUDTMember memUDTIdx, "TYPE", SYMBOLS_TYPE_LONG, "", _FALSE, 0, 0, 0
    Symbols_AddUDTMember memUDTIdx, "ELEMENTSIZE", SYMBOLS_TYPE_OFFSET, "", _FALSE, 0, 0, 0
    Symbols_AddUDTMember memUDTIdx, "IMAGE", SYMBOLS_TYPE_LONG, "", _FALSE, 0, 0, 0
    Symbols_AddUDTMember memUDTIdx, "SOUND", SYMBOLS_TYPE_LONG, "", _FALSE, 0, 0, 0
END SUB

FUNCTION __Symbols_GetSuffixLength%% (symName AS STRING)
    DIM upperName AS STRING: upperName = UCASE$(symName)

    IF LEN(upperName) >= 3 THEN
        DIM suffix3 AS STRING: suffix3 = RIGHT$(upperName, 3)
        SELECT CASE suffix3
            CASE "~%%", "~&&", "~%&"
                __Symbols_GetSuffixLength = 3
                EXIT FUNCTION
        END SELECT
    END IF

    IF LEN(upperName) >= 2 THEN
        DIM suffix2 AS STRING: suffix2 = RIGHT$(upperName, 2)
        SELECT CASE suffix2
            CASE "%%", "&&", "##", "~%", "~&", "%&", "~`"
                __Symbols_GetSuffixLength = 2
                EXIT FUNCTION
        END SELECT
    END IF

    IF LEN(upperName) >= 1 THEN
        DIM suffix1 AS STRING: suffix1 = RIGHT$(upperName, 1)
        SELECT CASE suffix1
            CASE "$", "%", "&", "!", "#", "`"
                __Symbols_GetSuffixLength = 1
                EXIT FUNCTION
        END SELECT
    END IF

    __Symbols_GetSuffixLength = 0
END FUNCTION

FUNCTION Symbols_GetSuffix$ (symName AS STRING)
    DIM suffixLength AS LONG: suffixLength = __Symbols_GetSuffixLength(symName)
    IF suffixLength = 0 THEN
        Symbols_GetSuffix = ""
    ELSE
        Symbols_GetSuffix = RIGHT$(symName, suffixLength)
    END IF
END FUNCTION

FUNCTION Symbols_GetTypeFromSuffix%% (nameWithSuffix AS STRING, defaultType AS LONG)
    SELECT CASE UCASE$(Symbols_GetSuffix(nameWithSuffix))
        CASE "$"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_STRING
        CASE "%%"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_BYTE
        CASE "~%%"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_UBYTE
        CASE "%"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_INTEGER
        CASE "~%"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_UINTEGER
        CASE "&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_LONG
        CASE "~&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_ULONG
        CASE "&&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_INTEGER64
        CASE "~&&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_UINTEGER64
        CASE "!"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_SINGLE
        CASE "#"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_DOUBLE
        CASE "##"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_FLOAT
        CASE "`"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_BIT
        CASE "~`"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_UBIT
        CASE "%&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_OFFSET
        CASE "~%&"
            Symbols_GetTypeFromSuffix = SYMBOLS_TYPE_UOFFSET
        CASE ELSE
            Symbols_GetTypeFromSuffix = defaultType
    END SELECT
END FUNCTION

FUNCTION __Symbols_StripSuffix$ (symName AS STRING)
    DIM suffixLength AS LONG: suffixLength = __Symbols_GetSuffixLength(symName)
    IF suffixLength = 0 THEN
        __Symbols_StripSuffix = symName
    ELSE
        __Symbols_StripSuffix = LEFT$(symName, LEN(symName) - suffixLength)
    END IF
END FUNCTION

FUNCTION __Symbols_EncodeDots$ (symName AS STRING)
    DIM suffix AS STRING: suffix = Symbols_GetSuffix(symName)
    DIM baseName AS STRING: baseName = __Symbols_StripSuffix(symName)

    DO WHILE INSTR(baseName, ".")
        DIM dotPos AS LONG: dotPos = INSTR(baseName, ".")
        baseName = LEFT$(baseName, dotPos - 1) + __SYMBOLS_DOT_TAG + MID$(baseName, dotPos + 1)
    LOOP

    __Symbols_EncodeDots = baseName + suffix
END FUNCTION

FUNCTION Symbols_MakeScopedConstName$ (scopeName AS STRING, symName AS STRING)
    IF LEN(scopeName) = 0 THEN
        Symbols_MakeScopedConstName = __Symbols_EncodeDots(__Symbols_StripSuffix(symName))
    ELSE
        Symbols_MakeScopedConstName = "__CONST_" + __Symbols_EncodeDots(__Symbols_StripSuffix(scopeName)) + "_" + __Symbols_EncodeDots(__Symbols_StripSuffix(symName))
    END IF
END FUNCTION

FUNCTION Symbols_MakeScopedLocalName$ (scopeName AS STRING, symName AS STRING)
    IF LEN(scopeName) = 0 THEN
        Symbols_MakeScopedLocalName = __Symbols_EncodeDots(__Symbols_StripSuffix(symName))
    ELSE
        Symbols_MakeScopedLocalName = "__LOCAL_" + __Symbols_EncodeDots(__Symbols_StripSuffix(scopeName)) + "_" + __Symbols_EncodeDots(__Symbols_StripSuffix(symName))
    END IF
END FUNCTION

FUNCTION Symbols_MakeTypedName$ (symName AS STRING, dataType AS LONG)
    Symbols_MakeTypedName = "VAR_TYPE_" + _TRIM$(STR$(dataType)) + "_" + __Symbols_EncodeDots(__Symbols_StripSuffix(symName))
END FUNCTION

FUNCTION Symbols_GetScopedLocalIdx& (scopeName AS STRING, symName AS STRING)
    IF LEN(scopeName) > 0 THEN
        DIM localIdx AS LONG: localIdx = Symbols_GetIdx(Symbols_MakeScopedLocalName(scopeName, symName))
        IF localIdx <> 0 THEN
            Symbols_GetScopedLocalIdx = localIdx
            EXIT FUNCTION
        END IF
    END IF

    Symbols_GetScopedLocalIdx = 0
END FUNCTION

FUNCTION Symbols_GetScopedConstIdx& (scopeName AS STRING, symName AS STRING)
    IF LEN(scopeName) > 0 THEN
        DIM localIdx AS LONG: localIdx = Symbols_GetIdx(Symbols_MakeScopedConstName(scopeName, symName))
        IF localIdx <> 0 THEN
            IF Symbols_Symbols(localIdx).isConstant THEN
                Symbols_GetScopedConstIdx = localIdx
                EXIT FUNCTION
            END IF
        END IF
    END IF

    DIM globalIdx AS LONG: globalIdx = Symbols_GetIdx(__Symbols_StripSuffix(symName))
    IF globalIdx <> 0 THEN
        IF Symbols_Symbols(globalIdx).isConstant THEN
            Symbols_GetScopedConstIdx = globalIdx
            EXIT FUNCTION
        END IF
    END IF

    Symbols_GetScopedConstIdx = 0
END FUNCTION

FUNCTION Symbols_Add& (symName AS STRING, dataType AS LONG, isConstant AS _BYTE, isShared AS _BYTE)
    ' Check if already exists (simple linear search for now)
    DIM i AS LONG
    DIM storedName AS STRING: storedName = __Symbols_EncodeDots(symName)
    DIM nameUpper AS STRING: nameUpper = UCASE$(__Symbols_StripSuffix(storedName))
    FOR i = 1 TO Symbols_SymbolCount
        IF UCASE$(__Symbols_StripSuffix(Symbols_Symbols(i).name)) = nameUpper THEN
            ' Already exists
            Symbols_Add = i
            EXIT FUNCTION
        END IF
    NEXT

    Symbols_SymbolCount = Symbols_SymbolCount + 1
    IF Symbols_SymbolCount > UBOUND(Symbols_Symbols) THEN
        REDIM _PRESERVE Symbols_Symbols(0 TO UBOUND(Symbols_Symbols) + 1000) AS Symbols_Symbol
    END IF
    Symbols_Symbols(Symbols_SymbolCount).name = storedName
    Symbols_Symbols(Symbols_SymbolCount).dataType = dataType
    Symbols_Symbols(Symbols_SymbolCount).isConstant = isConstant
    Symbols_Symbols(Symbols_SymbolCount).isShared = isShared
    Symbols_Symbols(Symbols_SymbolCount).bindPlainName = _FALSE
    Symbols_Symbols(Symbols_SymbolCount).isProcedure = _FALSE
    Symbols_Symbols(Symbols_SymbolCount).isArray = _FALSE
    Symbols_Symbols(Symbols_SymbolCount).isDynamicArray = _FALSE
    Symbols_Symbols(Symbols_SymbolCount).isArrayParameter = _FALSE
    Symbols_Symbols(Symbols_SymbolCount).arrayDimensions = 0
    Symbols_Symbols(Symbols_SymbolCount).arrayRangeNode = 0
    Symbols_Symbols(Symbols_SymbolCount).arrayLowerBoundNode = 0
    Symbols_Symbols(Symbols_SymbolCount).arrayUpperBoundNode = 0
    Symbols_Symbols(Symbols_SymbolCount).fixedStringLength = 0
    Symbols_Symbols(Symbols_SymbolCount).bitLength = 0
    Symbols_Add = Symbols_SymbolCount
END FUNCTION

FUNCTION Symbols_GetBuiltinUDTName$ (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_MEM
            Symbols_GetBuiltinUDTName = "__MEM"
        CASE ELSE
            Symbols_GetBuiltinUDTName = ""
    END SELECT
END FUNCTION

FUNCTION Symbols_IsFloatType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_SINGLE, SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
            Symbols_IsFloatType = _TRUE
        CASE ELSE
            Symbols_IsFloatType = _FALSE
    END SELECT
END FUNCTION

FUNCTION Symbols_IsBitType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BIT, SYMBOLS_TYPE_UBIT
            Symbols_IsBitType = _TRUE
        CASE ELSE
            Symbols_IsBitType = _FALSE
    END SELECT
END FUNCTION

FUNCTION Symbols_IsUnsignedType%% (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_UBYTE, SYMBOLS_TYPE_UINTEGER, SYMBOLS_TYPE_ULONG, SYMBOLS_TYPE_UINTEGER64, SYMBOLS_TYPE_UOFFSET, SYMBOLS_TYPE_UBIT
            Symbols_IsUnsignedType = _TRUE
        CASE ELSE
            Symbols_IsUnsignedType = _FALSE
    END SELECT
END FUNCTION

FUNCTION Symbols_GetTypeSizeBytes& (dataType AS LONG)
    SELECT CASE dataType
        CASE SYMBOLS_TYPE_BYTE, SYMBOLS_TYPE_UBYTE
            Symbols_GetTypeSizeBytes = _SIZE_OF_BYTE
        CASE SYMBOLS_TYPE_INTEGER, SYMBOLS_TYPE_UINTEGER
            Symbols_GetTypeSizeBytes = _SIZE_OF_INTEGER
        CASE SYMBOLS_TYPE_LONG, SYMBOLS_TYPE_ULONG
            Symbols_GetTypeSizeBytes = _SIZE_OF_LONG
        CASE SYMBOLS_TYPE_INTEGER64, SYMBOLS_TYPE_UINTEGER64
            Symbols_GetTypeSizeBytes = _SIZE_OF_INTEGER64
        CASE SYMBOLS_TYPE_SINGLE
            Symbols_GetTypeSizeBytes = _SIZE_OF_SINGLE
        CASE SYMBOLS_TYPE_DOUBLE
            Symbols_GetTypeSizeBytes = _SIZE_OF_DOUBLE
        CASE SYMBOLS_TYPE_FLOAT
            Symbols_GetTypeSizeBytes = _SIZE_OF_FLOAT
        CASE SYMBOLS_TYPE_OFFSET, SYMBOLS_TYPE_UOFFSET
            Symbols_GetTypeSizeBytes = _SIZE_OF_OFFSET
        CASE SYMBOLS_TYPE_BIT, SYMBOLS_TYPE_UBIT
            Symbols_GetTypeSizeBytes = 0
        CASE ELSE
            Symbols_GetTypeSizeBytes = 0
    END SELECT
END FUNCTION

FUNCTION Symbols_GetTypeSizeBits& (dataType AS LONG)
    IF dataType = SYMBOLS_TYPE_BIT _ORELSE dataType = SYMBOLS_TYPE_UBIT THEN
        Symbols_GetTypeSizeBits = 32
        EXIT FUNCTION
    END IF

    IF dataType = SYMBOLS_TYPE_FLOAT THEN
        IF _SIZE_OF_FLOAT = _SIZE_OF_DOUBLE THEN
            Symbols_GetTypeSizeBits = _SIZE_OF_FLOAT * 8
        ELSE
            Symbols_GetTypeSizeBits = 80
        END IF
        EXIT FUNCTION
    END IF

    Symbols_GetTypeSizeBits = Symbols_GetTypeSizeBytes(dataType) * 8
END FUNCTION

FUNCTION Symbols_GetNumberLiteralType%% (literalValue AS STRING)
    DIM upperLiteral AS STRING: upperLiteral = UCASE$(literalValue)

    DIM suffixType AS LONG: suffixType = Symbols_GetTypeFromSuffix(literalValue, SYMBOLS_TYPE_UNKNOWN)
    IF suffixType <> SYMBOLS_TYPE_UNKNOWN THEN
        Symbols_GetNumberLiteralType = suffixType
        EXIT FUNCTION
    END IF

    IF INSTR(upperLiteral, "F") > 0 THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_FLOAT
        EXIT FUNCTION
    ELSEIF INSTR(upperLiteral, "E") > 0 THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_SINGLE
        EXIT FUNCTION
    ELSEIF INSTR(upperLiteral, "D") > 0 _ORELSE INSTR(upperLiteral, ".") > 0 THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_DOUBLE
        EXIT FUNCTION
    END IF

    IF LEFT$(upperLiteral, 2) = "&H" _ORELSE LEFT$(upperLiteral, 2) = "&B" _ORELSE LEFT$(upperLiteral, 2) = "&O" THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_LONG
        EXIT FUNCTION
    END IF

    DIM numericValue AS _FLOAT: numericValue = VAL(literalValue)
    IF numericValue <= 32767## THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_INTEGER
    ELSEIF numericValue <= 2147483647## THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_LONG
    ELSEIF numericValue <= 9223372036854775807## THEN
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_INTEGER64
    ELSE
        Symbols_GetNumberLiteralType = SYMBOLS_TYPE_FLOAT
    END IF
END FUNCTION

FUNCTION Symbols_GetPromotedArithmeticType%% (leftType AS LONG, rightType AS LONG)
    DIM typeA AS LONG: typeA = leftType
    DIM typeB AS LONG: typeB = rightType

    IF typeA = SYMBOLS_TYPE_BIT THEN typeA = SYMBOLS_TYPE_LONG
    IF typeA = SYMBOLS_TYPE_UBIT THEN typeA = SYMBOLS_TYPE_ULONG
    IF typeB = SYMBOLS_TYPE_BIT THEN typeB = SYMBOLS_TYPE_LONG
    IF typeB = SYMBOLS_TYPE_UBIT THEN typeB = SYMBOLS_TYPE_ULONG

    DIM isFloatA AS _BYTE: isFloatA = Symbols_IsFloatType(typeA)
    DIM isFloatB AS _BYTE: isFloatB = Symbols_IsFloatType(typeB)
    DIM isUnsignedA AS _BYTE: isUnsignedA = Symbols_IsUnsignedType(typeA)
    DIM isUnsignedB AS _BYTE: isUnsignedB = Symbols_IsUnsignedType(typeB)
    DIM sizeA AS LONG: sizeA = Symbols_GetTypeSizeBits(typeA)
    DIM sizeB AS LONG: sizeB = Symbols_GetTypeSizeBits(typeB)

    IF typeA = typeB THEN
        Symbols_GetPromotedArithmeticType = typeA
    ELSEIF typeA = SYMBOLS_TYPE_UOFFSET _ORELSE typeB = SYMBOLS_TYPE_UOFFSET THEN
        Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_UOFFSET
    ELSEIF typeA = SYMBOLS_TYPE_OFFSET _ORELSE typeB = SYMBOLS_TYPE_OFFSET THEN
        Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_OFFSET
    ELSEIF (isFloatA _ANDALSO isFloatB) _ORELSE (isUnsignedA _ANDALSO isUnsignedB) THEN
        Symbols_GetPromotedArithmeticType = _IIF(sizeA > sizeB, typeA, typeB)
    ELSEIF sizeA = sizeB THEN
        IF isFloatA _ANDALSO NOT isFloatB THEN
            Symbols_GetPromotedArithmeticType = typeA
        ELSEIF NOT isFloatA _ANDALSO isFloatB THEN
            Symbols_GetPromotedArithmeticType = typeB
        ELSEIF isUnsignedA _ANDALSO NOT isUnsignedB THEN
            Symbols_GetPromotedArithmeticType = typeA
        ELSEIF NOT isUnsignedA _ANDALSO isUnsignedB THEN
            Symbols_GetPromotedArithmeticType = typeB
        ELSE
            Symbols_GetPromotedArithmeticType = typeA
        END IF
    ELSEIF sizeA < sizeB THEN
        IF isFloatA _ANDALSO NOT isFloatB THEN
            SELECT CASE typeA
                CASE SYMBOLS_TYPE_SINGLE
                    Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_DOUBLE
                CASE SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
                    Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_FLOAT
                CASE ELSE
                    Symbols_GetPromotedArithmeticType = typeA
            END SELECT
        ELSE
            Symbols_GetPromotedArithmeticType = typeB
        END IF
    ELSE
        IF NOT isFloatA _ANDALSO isFloatB THEN
            SELECT CASE typeB
                CASE SYMBOLS_TYPE_SINGLE
                    Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_DOUBLE
                CASE SYMBOLS_TYPE_DOUBLE, SYMBOLS_TYPE_FLOAT
                    Symbols_GetPromotedArithmeticType = SYMBOLS_TYPE_FLOAT
                CASE ELSE
                    Symbols_GetPromotedArithmeticType = typeB
            END SELECT
        ELSE
            Symbols_GetPromotedArithmeticType = typeA
        END IF
    END IF
END FUNCTION

FUNCTION Symbols_GetIdx& (symName AS STRING)
    DIM i AS LONG
    DIM nameUpper AS STRING: nameUpper = UCASE$(__Symbols_StripSuffix(__Symbols_EncodeDots(symName)))
    FOR i = 1 TO Symbols_SymbolCount
        IF UCASE$(__Symbols_StripSuffix(Symbols_Symbols(i).name)) = nameUpper THEN
            Symbols_GetIdx = i
            EXIT FUNCTION
        END IF
    NEXT
    Symbols_GetIdx = 0
END FUNCTION

FUNCTION Symbols_AddUDT& (udtName AS STRING)
    Symbols_UDTCount = Symbols_UDTCount + 1
    IF Symbols_UDTCount > UBOUND(Symbols_UDTs) THEN
        REDIM _PRESERVE Symbols_UDTs(0 TO UBOUND(Symbols_UDTs) + 100) AS Symbols_UDT
    END IF
    Symbols_UDTs(Symbols_UDTCount).name = udtName
    Symbols_UDTs(Symbols_UDTCount).memberStart = Symbols_UDTMemberCount + 1
    Symbols_UDTs(Symbols_UDTCount).memberCount = 0
    Symbols_AddUDT = Symbols_UDTCount
END FUNCTION

SUB Symbols_AddUDTMember (udtIdx AS LONG, mName AS STRING, mType AS LONG, mUDTName AS STRING, isArray AS _BYTE, arrayDimensions AS LONG, arrayRangeNode AS LONG, fixedStringLength AS LONG)
    Symbols_UDTMemberCount = Symbols_UDTMemberCount + 1
    IF Symbols_UDTMemberCount > UBOUND(Symbols_UDTMembers) THEN
        REDIM _PRESERVE Symbols_UDTMembers(0 TO UBOUND(Symbols_UDTMembers) + 1000) AS Symbols_UDTMember
    END IF
    Symbols_UDTMembers(Symbols_UDTMemberCount).name = mName
    Symbols_UDTMembers(Symbols_UDTMemberCount).dataType = mType
    Symbols_UDTMembers(Symbols_UDTMemberCount).udtName = mUDTName
    Symbols_UDTMembers(Symbols_UDTMemberCount).isArray = isArray
    Symbols_UDTMembers(Symbols_UDTMemberCount).arrayDimensions = arrayDimensions
    Symbols_UDTMembers(Symbols_UDTMemberCount).arrayRangeNode = arrayRangeNode
    Symbols_UDTMembers(Symbols_UDTMemberCount).fixedStringLength = fixedStringLength
    Symbols_UDTMembers(Symbols_UDTMemberCount).bitLength = 0
    Symbols_UDTs(udtIdx).memberCount = Symbols_UDTs(udtIdx).memberCount + 1
END SUB

FUNCTION Symbols_GetUDTMemberIdx& (udtName AS STRING, mName AS STRING)
    DIM uIdx AS LONG: uIdx = Symbols_GetUDTIdx(udtName)
    IF uIdx <> 0 THEN
        DIM i AS LONG
        FOR i = Symbols_UDTs(uIdx).memberStart TO Symbols_UDTs(uIdx).memberStart + Symbols_UDTs(uIdx).memberCount - 1
            IF UCASE$(Symbols_UDTMembers(i).name) = UCASE$(mName) THEN
                Symbols_GetUDTMemberIdx = i
                EXIT FUNCTION
            END IF
        NEXT
    END IF
    Symbols_GetUDTMemberIdx = 0
END FUNCTION

FUNCTION Symbols_GetUDTIdx& (udtName AS STRING)
    DIM i AS LONG
    DIM nameUpper AS STRING: nameUpper = UCASE$(udtName)
    FOR i = 1 TO Symbols_UDTCount
        IF UCASE$(Symbols_UDTs(i).name) = nameUpper THEN
            Symbols_GetUDTIdx = i
            EXIT FUNCTION
        END IF
    NEXT
    Symbols_GetUDTIdx = 0
END FUNCTION

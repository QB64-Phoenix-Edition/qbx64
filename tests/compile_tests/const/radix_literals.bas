$CONSOLE:ONLY
OPTION _EXPLICIT

CONST hexResourceType = &H8008
CONST octResourceType = &O100010
CONST bareOctResourceType = &100010
CONST binResourceType = &B1000000000001000
CONST paddedResourceType = &h00008008
CONST positiveResourceType& = &H8008&
CONST widenedResourceType& = &H8008
CONST unsignedResourceType = &H8008~&
CONST unsignedWord = &HFFFF~%
CONST negatedResourceType = -&H8008
CONST smallHex = &HFF
CONST smallOct = &O7
CONST smallBin = &B1
CONST longMask = &HFFFFFFFF
CONST wideMask = &HFFFFFFFFFFFFFFFF
CONST unsignedWideMask = &HFFFFFFFFFFFFFFFF~&&
CONST minWide = &H8000000000000000
CONST negatedMinWide = -&H8000000000000000

DIM resourceType AS INTEGER
resourceType = &H8008
DIM widened AS LONG
widened = &H8008
DIM maskValue AS LONG
maskValue = &HFFFF0000

IF resourceType <> &H8008 OR resourceType <> -32760 THEN _ECHO "Resource type comparison failed": SYSTEM 1
IF hexResourceType <> resourceType OR octResourceType <> resourceType OR bareOctResourceType <> resourceType THEN _ECHO "Legacy CONST failed": SYSTEM 1
IF binResourceType <> resourceType OR paddedResourceType <> resourceType THEN _ECHO "Binary or padded CONST failed": SYSTEM 1
IF &O100010 <> resourceType OR &100010 <> resourceType OR &B1000000000001000 <> resourceType THEN _ECHO "Radix expression failed": SYSTEM 1
IF &h00008008 <> resourceType OR &o000100010 <> resourceType OR &b01000000000001000 <> resourceType THEN _ECHO "Leading zeros changed the value": SYSTEM 1
IF smallHex <> 255 OR smallOct <> 7 OR smallBin <> 1 THEN _ECHO "Short radix CONST was sign-extended": SYSTEM 1
IF -&H8008 <> 32760 OR negatedResourceType <> 32760 OR LEN(-&H8008) <> 2 THEN _ECHO "Negation failed": SYSTEM 1

IF positiveResourceType& <> 32776 OR &H8008& <> 32776 OR &100010& <> 32776 THEN _ECHO "LONG suffix failed": SYSTEM 1
IF widenedResourceType& <> -32760 OR widened <> -32760 OR &H8008% <> -32760 THEN _ECHO "INTEGER sign extension failed": SYSTEM 1
IF (maskValue AND &HFFFF) <> -65536 OR (maskValue AND &HFFFF&) <> 0 THEN _ECHO "LONG bit masking failed": SYSTEM 1
IF unsignedResourceType <> 32776 OR &H8008~& <> 32776 OR unsignedWord <> 65535 THEN _ECHO "Unsigned suffix failed": SYSTEM 1
IF &HFF%% <> -1 OR &HFF~%% <> 255 THEN _ECHO "Byte suffix failed": SYSTEM 1
IF &H1`1 <> -1 OR &H1~`1 <> 1 THEN _ECHO "Bit suffix failed": SYSTEM 1

IF &H7FFF <> 32767 OR &H8000 <> -32768 OR &HFFFF <> -1 OR &H10000 <> 65536 THEN _ECHO "16-bit boundary failed": SYSTEM 1
IF &H7FFFFFFF <> 2147483647 OR &H80000000 <> -2147483648 OR longMask <> -1 THEN _ECHO "32-bit boundary failed": SYSTEM 1
IF &O200000 <> 65536 OR &O37777777777 <> -1 OR &O40000000000 <> 4294967296 THEN _ECHO "Octal boundary failed": SYSTEM 1
IF &H100000000 <> 4294967296 OR &HFFFFFFFFFFFFFFFF <> -1 OR wideMask <> -1 THEN _ECHO "64-bit boundary failed": SYSTEM 1
IF &O1777777777777777777777 <> -1 OR minWide <> -9223372036854775808 THEN _ECHO "64-bit sign failed": SYSTEM 1
IF -&H8000000000000000 <> minWide OR negatedMinWide <> minWide THEN _ECHO "64-bit negation failed": SYSTEM 1
IF unsignedWideMask <> 18446744073709551615~&& THEN _ECHO "Unsigned 64-bit value failed": SYSTEM 1
IF &H8008&& <> 32776 OR &HFFFFFFFF&& <> 4294967295 THEN _ECHO "64-bit suffix failed": SYSTEM 1

IF LEN(&H8008) <> 2 OR LEN(hexResourceType) <> 2 OR LEN(&H8008&) <> 4 THEN _ECHO "Resource type width failed": SYSTEM 1
IF LEN(&HFFFF) <> 2 OR LEN(&H10000) <> 4 OR LEN(&HFFFFFFFF) <> 4 THEN _ECHO "16-bit or 32-bit width failed": SYSTEM 1
IF LEN(&H100000000) <> 8 OR LEN(&HFFFFFFFFFFFFFFFF) <> 8 THEN _ECHO "64-bit width failed": SYSTEM 1

DIM octalString AS STRING * &12
IF LEN(octalString) <> 10 THEN _ECHO "Octal type length failed": SYSTEM 1

DATA &Hello
DIM rawData AS STRING
READ rawData
IF rawData <> "&Hello" THEN _ECHO "DATA text changed": SYSTEM 1

_ECHO "OK"
SYSTEM

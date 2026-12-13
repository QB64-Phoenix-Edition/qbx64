$CONSOLE:ONLY
OPTION _EXPLICIT

TYPE PackedRecord
    tag AS _BYTE
    samples(1 TO 3) AS INTEGER
END TYPE

TYPE AlignedRecord _ALIGNED
    tag AS _BYTE
    samples(1 TO 3) AS INTEGER
END TYPE

TYPE NestedRecord
    items(1 TO 2) AS PackedRecord
    tail AS STRING * 3
END TYPE

DIM packed AS PackedRecord, aligned AS AlignedRecord, nested AS NestedRecord
DIM fixedRecords(1 TO 2) AS NestedRecord
REDIM dynamicRecords(1 TO 2) AS NestedRecord

DescribeSize "packed", LEN(PackedRecord), _MEM(packed)
DescribeSize "aligned", LEN(aligned), _MEM(aligned)
DescribeSize "nested", LEN(nested), _MEM(nested)
DescribeSize "fixed array", LEN(fixedRecords()), _MEM(fixedRecords())
DescribeSize "dynamic array", LEN(dynamicRecords()), _MEM(dynamicRecords())
DescribeSize "element", LEN(fixedRecords(2)), _MEMELEMENT(fixedRecords(2))
SYSTEM

SUB DescribeSize (description AS STRING, BYVAL byteCount AS _INTEGER64, BYVAL block AS _MEM)
    _ECHO description + ":" + STR$(byteCount) + "," + STR$(block.SIZE) + "," + STR$(block.ELEMENTSIZE)
    _MEMFREE block
END SUB

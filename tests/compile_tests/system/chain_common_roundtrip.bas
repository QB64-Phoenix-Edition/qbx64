$CONSOLE:ONLY
OPTION _EXPLICIT

TYPE ItemInfo
    title AS STRING
    count AS LONG
END TYPE

DIM fixedGrid(1 TO 2, -1 TO 1) AS INTEGER
DIM fixedRow(2 TO 3) AS LONG
COMMON aNum AS INTEGER
COMMON aText AS STRING
COMMON / MyBlock / blkVal AS LONG, dynArr() AS LONG, item AS ItemInfo, fixedGrid() AS INTEGER, fixedRow() AS LONG

aNum = 42
aText = "HelloChain"
blkVal = 999
REDIM dynArr(1 TO 3) AS LONG
dynArr(1) = 10
dynArr(2) = 20
dynArr(3) = 30
item.title = "Sword"
item.count = 7
fixedGrid(2, -1) = 11
fixedGrid(1, 0) = 22
fixedRow(2) = 33
fixedRow(3) = 44

DIM tmpDir AS STRING, childBas AS STRING, childExe AS STRING, exeExt AS STRING, sep AS STRING
tmpDir = _DIR$("TEMP")
IF INSTR(_OS$, "[WINDOWS]") > 0 THEN
    exeExt = ".exe"
    sep = "\"
ELSE
    exeExt = ""
    sep = "/"
END IF

childBas = tmpDir + "qbx_chain_common_child.bas"
childExe = tmpDir + "qbx_chain_common_child" + exeExt

OPEN childBas FOR OUTPUT AS #1
PRINT #1, "$CONSOLE:ONLY"
PRINT #1, "OPTION _EXPLICIT"
PRINT #1, "TYPE ItemInfo"
PRINT #1, "    title AS STRING"
PRINT #1, "    count AS LONG"
PRINT #1, "END TYPE"
PRINT #1, "DIM childGrid(1 TO 2, -1 TO 1) AS INTEGER"
PRINT #1, "DIM childRow(2 TO 3) AS LONG"
PRINT #1, "COMMON rNum AS INTEGER"
PRINT #1, "COMMON rText AS STRING"
PRINT #1, "COMMON /MyBlock/ rBlk AS LONG, rArr() AS LONG, rItem AS ItemInfo, childGrid() AS INTEGER, childRow() AS LONG"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_NUM:" + CHR$(34) + "; rNum"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_TEXT:" + CHR$(34) + "; rText"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_BLK:" + CHR$(34) + "; rBlk"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_ARR:" + CHR$(34) + "; LBOUND(rArr); UBOUND(rArr); rArr(1); rArr(2); rArr(3)"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_UDT:" + CHR$(34) + "; rItem.title; rItem.count"
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_FIXED:[" + CHR$(34) + "; childGrid(2, -1); childGrid(1, 0); childRow(2); childRow(3); " + CHR$(34) + "]" + CHR$(34)
PRINT #1, "_ECHO " + CHR$(34) + "CHILD_ARG:" + CHR$(34) + "; COMMAND$(1)"
PRINT #1, "SYSTEM"
CLOSE #1

DIM qbcBin AS STRING
qbcBin = ".." + sep + ".." + sep + ".." + sep + "qbc" + exeExt
DIM rc AS LONG
rc = SHELL(qbcBin + " -q " + CHR$(34) + childBas + CHR$(34) + " -o " + CHR$(34) + childExe + CHR$(34))
KILL childBas
IF rc <> 0 THEN
    _ECHO "COMPILE_FAILED"; rc
    SYSTEM 1
END IF

_ECHO "PARENT_READY"
CHAIN childExe, "param1"
SYSTEM

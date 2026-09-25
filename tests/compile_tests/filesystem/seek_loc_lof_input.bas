$CONSOLE:ONLY
DIM testFile AS STRING
testFile = "test_io_temp.bin"

' Create file with 26 bytes "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
OPEN testFile FOR BINARY AS #1
PUT #1, , "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
CLOSE #1

' Reopen for binary reading/seeking
OPEN testFile FOR BINARY AS #1
_ECHO "LOF:"; LOF(1)
_ECHO "LOF#:"; LOF(#1)
_ECHO "Initial SEEK:"; SEEK(1)
_ECHO "Initial LOC:"; LOC(1)

DIM chunk AS STRING
chunk = INPUT$(5, 1)
_ECHO "Chunk 1:"; chunk
_ECHO "After Read LOC:"; LOC(1)
_ECHO "After Read SEEK:"; SEEK(1)

chunk = INPUT$(5, #1)
_ECHO "Chunk 2:"; chunk

' Seek with statement
SEEK #1, 15
_ECHO "SEEK to 15:"; SEEK(1)
_ECHO "Read from 15:"; INPUT$(3, #1)

SEEK 1, 1
_ECHO "SEEK to 1:"; SEEK(#1)
_ECHO "Read from 1:"; INPUT$(4, 1)

CLOSE #1
KILL testFile

' Random mode test
DIM rndFile AS STRING
rndFile = "test_rnd_temp.dat"
OPEN rndFile FOR RANDOM AS #2 LEN = 10
DIM rec AS STRING * 10
rec = "1234567890"
PUT #2, 1, rec
PUT #2, 3, rec
_ECHO "Random LOC:"; LOC(#2)
_ECHO "Random SEEK:"; SEEK(#2)
SEEK #2, 2
_ECHO "Random SEEK after seek to 2:"; SEEK(2)
CLOSE #2
KILL rndFile

SYSTEM

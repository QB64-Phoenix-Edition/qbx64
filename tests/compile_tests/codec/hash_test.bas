$CONSOLE:ONLY

t$ = "QB64 Phoenix Edition"
_ECHO "   Text: "; t$
_ECHO "Txt-Len: "; LTRIM$(STR$(LEN(t$)))
_ECHO "-----------------------------------------"
_ECHO "Adler32: "; RIGHT$("00000000" + HEX$(_ADLER32(t$)), 8)
_ECHO "  Crc32: "; RIGHT$("00000000" + HEX$(_CRC32(t$)), 8)
_ECHO "    Md5: "; _MD5$(t$)
_ECHO "   Sha1: "; _SHA1$(t$)
_ECHO " Sha256: "; _SHA256$(t$)
_ECHO
t$ = ""
_ECHO "   Text: "; t$
_ECHO "Txt-Len: "; LTRIM$(STR$(LEN(t$)))
_ECHO "-----------------------------------------"
_ECHO "Adler32: "; RIGHT$("00000000" + HEX$(_ADLER32(t$)), 8)
_ECHO "  Crc32: "; RIGHT$("00000000" + HEX$(_CRC32(t$)), 8)
_ECHO "    Md5: "; _MD5$(t$)
_ECHO "   Sha1: "; _SHA1$(t$)
_ECHO " Sha256: "; _SHA256$(t$)

SYSTEM

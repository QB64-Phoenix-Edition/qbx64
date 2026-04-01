#define VARPTR_TAG_List_Num(t) \
    t(VARPTR_TAG_BYTE, 1, BAS_BYTE) t(VARPTR_TAG_UBYTE, 129, BAS_UBYTE) \
    t(VARPTR_TAG_INT,  2, BAS_INT)  t(VARPTR_TAG_UINT,  130, BAS_UINT) \
    t(VARPTR_TAG_SNG,  4, BAS_SNG) \
    t(VARPTR_TAG_OFFS, 5, BAS_OFFS) t(VARPTR_TAG_UOFFS, 133, BAS_UOFFS) \
    t(VARPTR_TAG_FLT,  6, BAS_FLT) \
    t(VARPTR_TAG_DBL,  8, BAS_DBL) \
    t(VARPTR_TAG_LNG, 20, BAS_LNG)  t(VARPTR_TAG_ULONG, 148, BAS_ULONG)
#define VARPTR_TAG_List_Str(t) \
    t(VARPTR_TAG_STR,  3, BAS_STR)

enum {
      #define t(t,v,type) t = v,
      VARPTR_TAG_List_Num(t)
      VARPTR_TAG_List_Str(t)
      #undef t
      VARPTR_LENGTH = (1 + (sizeof(unsigned long)))
     };
    /* QB64 uses INT64=5, BIT=64+n , but for now we don't support them */

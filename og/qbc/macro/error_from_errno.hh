#include <errno.h>
#include "macro/translate_errno.hh"

    int B_ERROR_TranslateErrno() { return B_ERROR_TranslateErrno(errno); }
    #define B_ERROR_Errno() B_ERROR(B_ERROR_TranslateErrno())

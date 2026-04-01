#include <unistd.h> // isatty

#include "macro/qbfpstream.hh"
#include "macro/consolestream.hh"

    PrintStreamBase& GetStdout() { static QbFPstream out(1); return out; }
    PrintStreamBase& GET_STDOUT() { static PrintStreamBase& result = isatty(1) ? cons : GetStdout(); return result; }

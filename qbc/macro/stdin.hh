#include <unistd.h> // isatty

#include "macro/qbfistream.hh"
#include "macro/consolestream.hh"

    InputStreamBase& GetStdin()  { static QbFIstream in(0); return in; }
    InputStreamBase& GET_STDIN() { static InputStreamBase& result = isatty(0) ? cons : GetStdin(); return result; }

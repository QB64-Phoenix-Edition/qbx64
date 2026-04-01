#include <sys/time.h>
#include "macro/times_dates.hh"

    std::string B_FuncTIME_S()
    {
        // hh:mm:ss
        std::time_t t = std::time(0);
        char Buf[32];
        return std::string(Buf, std::strftime(Buf, sizeof(Buf), "%H:%M:%S", std::localtime(&t)));
    }

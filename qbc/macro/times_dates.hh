#include <cstdio>
#include <ctime>
#include "macro/error_from_errno.hh"

    void TrySetTime(const std::string& str)
    {
        int month=0,
              day=0,
             year=0,
             hour=0,
           minute=0,
           second=0;
        int n = std::sscanf(str.c_str(),
            "%d%*[-/]%d%*[-/]%d %d:%d:%d",
            &month,
            &day,
            &year,
            &hour,
            &minute,
            &second);
        if(year >= 0 && year < 100) year += 1900;

        if(n < 3) { Error: B_ERROR(5); } // Illegal function call 

        struct tm tm;
        tm.tm_sec  = second;
        tm.tm_min  = minute;
        tm.tm_hour = hour;
        tm.tm_mday = day;
        tm.tm_mon  = month - 1;
        tm.tm_year = year  - 1900;
        auto t = std::mktime(&tm); if(t == (decltype(t))-1) goto Error;
        if(stime(&t) < 0) B_ERROR_Errno(); // stime is not in std::
    }

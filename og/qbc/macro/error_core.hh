#include <cstdio>
#include <cstdlib> // abort

#if defined(__GLIBC__)
          }
# include <execinfo.h> /* GNU libc backtrace support */
namespace {
#endif

    extern "C"
    {
    int B_ERL_VALUE;
    int B_ERR_VALUE;

    void B_LibDone();

    void B_Error_Terminate() __attribute__((noreturn));
    void B_Error_Terminate()
    {
        B_LibDone();

        #if defined(__GLIBC__)
        const unsigned max_trace = 64;
        void* backtraces[max_trace];
        int n_trace    = backtrace(backtraces, max_trace);
        char** symbols = backtrace_symbols(backtraces, n_trace);

        if(n_trace > 0)
        {
            std::fprintf(stderr, "Backtrace:\n");
            for(int n=0; n<n_trace; ++n)
                std::fprintf(stderr, "%4d -- %p (%s)\n", n, backtraces[n], symbols[n]);
        }
        #endif

        std::abort();
    }
    }

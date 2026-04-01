#include <vector>

/* Linux-specific: */
#include <sys/io.h>

#define inportb(x)    inb(x)
#define outportb(p,x) outb(x,p)

#if defined(__BORLANDC__) || defined(DJGPP)
# include <dos.h>
#endif

#include "macro/error_from_errno.hh"

    void GetIOperm(int port)
    {
        static std::vector<bool> permissions(0x400, false);
        if(permissions[port])
        {
            return;
        }

        int i = ioperm(port, 1, 1);
        if(i == -1)
        {
            B_ERROR_Errno();
        }

        permissions[port] = true;
    }

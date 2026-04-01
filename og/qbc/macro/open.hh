#include <unistd.h>   // open,close
#include <fcntl.h>    // O_RDONLY
#include <sys/file.h> // flock

#include "macro/filedescriptor.hh"
#include "macro/error_from_errno.hh"
#include "macro/ucases.hh"

    void B_OPEN_Do(const char* filename, BAS_INT filenumber,  unsigned mode_bitmask, BAS_LNG reclen=0)
    {
        if(fdmap.find(filenumber) != fdmap.end()) B_ERROR(55); // file already open
        if(reclen < 0) B_ERROR(63); // bad record length

        unsigned mode    = mode_bitmask >> 4;

        if(mode > 5 || mode==4 || (mode_bitmask&3) == 0) B_ERROR(54); // bad file mode

        bool access_read  = mode_bitmask&1;
        bool access_write = mode_bitmask&2;
        bool lock_read    = mode_bitmask&4;
        bool lock_write   = mode_bitmask&8;

        // modes:   
        //   0=INPUT
        //   1=OUTPUT
        //   2=RANDOM
        //   3=APPEND
        //   5=BINARY
        // these values are chosen for compatibility with FILEATTR.

        bool create   = access_write;
        bool truncate = access_write && !access_read && mode!=3; // Disabled for Append
        bool append   = access_write && mode==3;

        unsigned open_flags = access_read ? access_write ? O_RDWR : O_RDONLY : O_WRONLY;
        if(create)    open_flags |= O_CREAT;
        if(truncate)  open_flags |= O_TRUNC;
        if(append)    open_flags |= O_APPEND;

        if(reclen == 0) reclen = (mode==2 || mode==5) ? 128 : 512;
        if(mode == 5) reclen = 1; // For BINARY files, ignore the record length

        if(B_FuncUCASE_S(filename) == "CONS:")
        {
            // TODO: Create a fdmap entry that points to GET_STDOUT() instead
        }
        if(B_FuncUCASE_S(filename) == "SCRN:"
        || B_FuncUCASE_S(filename) == "KYBD:")
        {
            // TODO: Create a fdmap entry that points to cons instead
        }
        if(B_FuncUCASE_S(filename) == "LPT1:"
        || B_FuncUCASE_S(filename) == "LPT1:BIN")
        {
            // TODO: Create a fdmap entry that points to GET_PRINTER() instead
        }

        int fd = open(filename, open_flags, 0644);
        if(fd < 0) B_ERROR_Errno();

        int lock_status = flock(fd, (lock_write || lock_read) ? LOCK_EX : LOCK_SH);
        if((lock_read || lock_write) && lock_status < 0)
        {
            close(fd);
            B_ERROR_Errno();
        }
        if(fd >= 0)
        {
            fdmap.emplace(filenumber, std::make_shared<FileDescriptor>(fd,reclen, access_read,access_write));
            fdmap[filenumber]->mode_bitmask = mode_bitmask;
        }
    }

    template<typename...T>
    void B_OPEN(const std::string& filename, T&&... rest)
    {
        B_OPEN_Do(filename.c_str(), std::forward<T>(rest)...);
    }

    template<typename...T>
    void B_OPEN(const char* filename, T&&... rest)
    {
        B_OPEN_Do(filename, std::forward<T>(rest)...);
    }

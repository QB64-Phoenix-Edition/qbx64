#include <vector>
#include <cstdio>

#include "macro/printstreambase.hh"
#include "macro/error_from_errno.hh"

    /* File writing */
    class QbFPstream: public PrintStreamBase
    {
    public:
        FILE* fp;
        unsigned width;
        std::vector<char> buffer;
    public:
        QbFPstream(int fd, unsigned reclen=0) : fp(fd < 0 ? nullptr : fdopen(fd, "w")), width(80)
        {
            if(fd < 0) return;
            if(!fp) std::perror("fdopen(\"w\"\051"); // \051 codes for ')'
            else if(reclen) { buffer.resize(reclen); std::setvbuf(fp, &buffer[0], _IOFBF, reclen); }
        }

        virtual unsigned GetXpos() const
        {
            return 0;
        }
        virtual unsigned GetXsize() const
        {
            return width;
        }
        virtual void SetXsize(unsigned n)
        {
            width = n;
        }
        virtual void DoCRLF()
        {
            std::fputc('\n', fp);
            std::fflush(fp);
        }
        virtual void Write(const void* buf, size_t n)
        {
            std::size_t res = std::fwrite(buf, 1, n, fp);
            if(!res) B_ERROR_Errno();
            std::fflush(fp);
        }
    };

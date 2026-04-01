#include <vector>
#include <map>
#include <memory>
#include "macro/qbfpstream.hh"
#include "macro/qbfistream.hh"

    struct FileDescriptor
    {
        int fd; // system filedescriptor
        QbFPstream fpout;
        QbFIstream fpin;

        std::size_t record_width;

        struct Field
        {
            std::size_t offset;
            std::size_t width;
            std::string* target;
        };

        std::vector<Field> fields;

        bool readable;
        bool writable;
        unsigned mode_bitmask; // saved for FILEATTR

    public:
        FileDescriptor(int f, unsigned reclen, bool r,bool w)
            : fd(f),
              fpout(w ? f : -1, reclen),
              fpin(r ? f : -1, reclen),
              record_width(reclen),
              fields(), readable(r), writable(w)
        {
        }
    };

    // fdmap is std::map rather than std::unordered_map,
    // because we need numeric ordering for FREEFILE to work.
    //
    std::map<int/*qbasic filenum*/, std::shared_ptr<FileDescriptor>> fdmap;

#include "qbx_filesystem.hpp"
#include "qbx_error.hpp"
#include <cstdio>
#include <string>

namespace QBX {
    namespace FileSystem {
        void WriteFile(std::string_view path, std::string_view contents) {
            std::FILE *f = std::fopen(std::string(path).c_str(), "wb");
            if (!f) {
                Error::Raise(Error::Code::PathNotFound);
                return;
            }
            if (!contents.empty()) {
                std::fwrite(contents.data(), 1, contents.size(), f);
            }
            std::fclose(f);
        }
    }
}

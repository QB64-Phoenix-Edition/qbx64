// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_filesystem.hpp"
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
    } // namespace FileSystem
} // namespace QBX

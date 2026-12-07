// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_filesystem.hpp"

#include <fstream>
#include <sstream>

namespace QBX {

    namespace FileSystem {

        DString ReadFile(std::string_view path) {
            std::ifstream file(std::string(path), std::ios::binary);
            if (!file) {
                return DString("");
            }
            std::ostringstream contents;
            contents << file.rdbuf();
            return DString(contents.str());
        }

    } // namespace FileSystem

} // namespace QBX

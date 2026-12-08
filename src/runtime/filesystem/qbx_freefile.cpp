// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_fileio.hpp"
#include "qbx_filesystem.hpp"

namespace QBX {
    namespace FileSystem {

        int64_t FreeFile() {
            for (int64_t handle = 1;; ++handle) {
                if (!FileIO::IsOpen(handle)) {
                    return handle;
                }
            }
        }

    } // namespace FileSystem
} // namespace QBX

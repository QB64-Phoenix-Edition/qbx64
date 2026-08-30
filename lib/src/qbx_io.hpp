#pragma once

#include "qbx_boolean.hpp"
#include "qbx_fileio.hpp"
#include "qbx_network.hpp"
#include "qbx_string.hpp"

#include <cstdint>

namespace QBX {

    namespace IO {

        // Unified I/O entry points that dispatch between file handles (positive)
        // and network handles (negative, managed by QBX::Network).

        [[nodiscard]] inline QBBool Eof(int64_t handle) {
            if (handle < 0) {
                return Network::Eof(handle);
            }
            return FileIO::Eof(handle);
        }

        [[nodiscard]] inline int64_t Lof(int64_t handle) {
            if (handle < 0) {
                return Network::Lof(handle);
            }
            return FileIO::Lof(handle);
        }

        [[nodiscard]] inline int64_t Loc(int64_t handle) {
            if (handle < 0) {
                return 0;
            }
            return FileIO::Loc(handle);
        }


        inline void Lock(int64_t handle, int64_t start, int64_t end) {
            if (handle >= 0) {
                FileIO::Lock(handle, start, end);
            }
        }

        inline void Unlock(int64_t handle, int64_t start, int64_t end) {
            if (handle >= 0) {
                FileIO::Unlock(handle, start, end);
            }
        }

        inline void Close(int64_t handle) {
            if (handle < 0) {
                Network::Close(handle);
            } else {
                FileIO::Close(handle);
            }
        }

        inline void CloseAll() {
            FileIO::CloseAll();
            Network::CloseAll();
        }

        [[nodiscard]] inline DString GetString(int64_t handle) {
            if (handle < 0) {
                return Network::GetString(handle);
            }
            return FileIO::GetString(handle);
        }

        [[nodiscard]] inline DString GetString(int64_t handle, int64_t record) {
            if (handle < 0) {
                return Network::GetString(handle);
            }
            return FileIO::GetString(handle, record);
        }

        inline void GetBytes(int64_t handle, void *buffer, std::size_t size) {
            if (handle < 0) {
                Network::GetBytes(handle, buffer, size);
            } else {
                FileIO::GetBytes(handle, buffer, size);
            }
        }

        inline void GetBytes(int64_t handle, void *buffer, std::size_t size, int64_t record) {
            if (handle < 0) {
                Network::GetBytes(handle, buffer, size);
            } else {
                FileIO::GetBytes(handle, buffer, size, record);
            }
        }

        inline void PutString(int64_t handle, const DString &data) {
            if (handle < 0) {
                Network::PutString(handle, data);
            } else {
                FileIO::PutString(handle, data);
            }
        }

        inline void PutString(int64_t handle, const DString &data, int64_t record) {
            if (handle < 0) {
                Network::PutString(handle, data);
            } else {
                FileIO::PutString(handle, data, record);
            }
        }

        inline void PutBytes(int64_t handle, const void *data, std::size_t size) {
            if (handle < 0) {
                Network::PutBytes(handle, data, size);
            } else {
                FileIO::PutBytes(handle, data, size);
            }
        }

        inline void PutBytes(int64_t handle, const void *data, std::size_t size, int64_t record) {
            if (handle < 0) {
                Network::PutBytes(handle, data, size);
            } else {
                FileIO::PutBytes(handle, data, size, record);
            }
        }

        inline void GetField(int64_t handle, int64_t record = -1) {
            if (handle >= 0) {
                FileIO::GetField(handle, record);
            }
        }

        inline void PutField(int64_t handle, int64_t record = -1) {
            if (handle >= 0) {
                FileIO::PutField(handle, record);
            }
        }
    } // namespace IO

} // namespace QBX

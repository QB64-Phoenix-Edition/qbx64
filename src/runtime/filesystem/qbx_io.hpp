#pragma once

#include "math/qbx_boolean.hpp"
#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "qbx_fileio.hpp"
#include "network/qbx_network.hpp"
#include "string/qbx_string.hpp"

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

        [[nodiscard]] inline int64_t Seek(int64_t handle) {
            if (handle <= 0) {
                return 0;
            }
            return FileIO::Seek(handle);
        }

        inline void Seek(int64_t handle, int64_t position) {
            if (handle > 0) {
                FileIO::Seek(handle, position);
            }
        }

        [[nodiscard]] inline DString InputString(int64_t count, int64_t handle) {
            if (handle == 0) {
                return Console::InputString(count, 0);
            }
            if (handle < 0) {
                if (count <= 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return DString("");
                }
                std::string buf(static_cast<std::size_t>(count), '\0');
                Network::GetBytes(handle, buf.data(), static_cast<std::size_t>(count));
                return DString(buf);
            }
            return FileIO::InputString(count, handle);
        }

        inline void Ioctl(int64_t handle, const DString &cmd) {
            if (handle <= 0) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            FileIO::Ioctl(handle, cmd);
        }

        [[nodiscard]] inline DString IoctlString(int64_t handle) {
            if (handle <= 0) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }
            return FileIO::IoctlString(handle);
        }

        [[nodiscard]] inline int64_t FileAttr(int64_t handle, int64_t attr) {
            return FileIO::FileAttr(handle, attr);
        }

        inline void Lock(int64_t handle, int64_t start, int64_t end) {
            if (handle <= 0) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            FileIO::Lock(handle, start, end);
        }

        inline void Unlock(int64_t handle, int64_t start, int64_t end) {
            if (handle <= 0) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            FileIO::Unlock(handle, start, end);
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

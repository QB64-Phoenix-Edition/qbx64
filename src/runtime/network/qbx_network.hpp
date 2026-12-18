#pragma once

#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {

    namespace Network {

        // Platform networking initialisation/cleanup. Called from qbx main().
        void Initialize();
        void Shutdown();

        // Connection-opening functions return a negative handle on success, 0 on failure.
        // Handles are internal id values encoded as -(id + 1) so they do not collide
        // with positive file numbers used by QBX::FileIO.
        int64_t OpenClient(std::string_view info);
        int64_t OpenHost(std::string_view info);
        int64_t OpenConnection(int64_t hostHandle);

        QBBool Connected(int64_t handle);
        DString ConnectionAddress(int64_t handle);
        int32_t StatusCode(int64_t handle);

        int64_t Lof(int64_t handle);
        QBBool Eof(int64_t handle);

        DString GetString(int64_t handle);
        void GetBytes(int64_t handle, void *buffer, std::size_t size);
        void PutString(int64_t handle, const DString &data);
        void PutBytes(int64_t handle, const void *data, std::size_t size);

        void Close(int64_t handle);
        void CloseAll();

        DString EncodeURL(std::string_view url);
        DString DecodeURL(std::string_view url);

    } // namespace Network

} // namespace QBX

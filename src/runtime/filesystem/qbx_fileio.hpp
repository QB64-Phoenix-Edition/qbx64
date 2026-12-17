#include <utility>
#include <vector>
#pragma once

#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace QBX {

    namespace FileIO {

        enum class Mode : int32_t {
            Input,
            Output,
            Append,
            Binary,
            Random,
        };

        enum class AccessMode : int32_t {
            Default = 0,
            Read = 1,
            Write = 2,
            ReadWrite = 3,
        };

        enum class ShareMode : int32_t {
            Default = 0,
            Shared = 1,
            LockRead = 2,
            LockWrite = 3,
            LockReadWrite = 4,
        };

        void Open(int64_t fileNum, std::string_view path, Mode mode, int64_t recordLen = -1, bool hasRecordLen = false,
                  AccessMode accessMode = AccessMode::Default, ShareMode shareMode = ShareMode::Default);
        void OpenLegacyMode(int64_t fileNum, std::string_view path, const DString &modeStr, int64_t recordLen = -1, bool hasRecordLen = false);
        void Lock(int64_t fileNum, int64_t start, int64_t end);
        void Unlock(int64_t fileNum, int64_t start, int64_t end);
        void Close(int64_t fileNum);
        void CloseAll();
        [[nodiscard]] bool IsOpen(int64_t fileNum);
        void Print(int64_t fileNum, const DString &text, bool newline);
        DString ReadLine(int64_t fileNum);
        QBBool Eof(int64_t fileNum);
        int64_t Lof(int64_t fileNum);
        int64_t Loc(int64_t fileNum);
        void Seek(int64_t fileNum, int64_t position);
        int64_t Seek(int64_t fileNum);
        DString InputString(int64_t count, int64_t fileNum);
        void Ioctl(int64_t fileNum, const DString &cmd);
        DString IoctlString(int64_t fileNum);
        int64_t FileAttr(int64_t fileNum, int64_t attribute);

        DString GetString(int64_t fileNum, int64_t record = -1);
        void GetBytes(int64_t fileNum, void *buffer, std::size_t size, int64_t record = -1);
        void PutString(int64_t fileNum, const DString &text, int64_t record = -1);
        void PutBytes(int64_t fileNum, const void *data, std::size_t size, int64_t record = -1);

        void Field(int64_t fileNum, const std::vector<std::pair<int64_t, DString *>> &fields);
        void GetField(int64_t fileNum, int64_t record = -1);
        void PutField(int64_t fileNum, int64_t record = -1);
    } // namespace FileIO

} // namespace QBX

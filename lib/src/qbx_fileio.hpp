#pragma once

#include "qbx_boolean.hpp"
#include "qbx_string.hpp"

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

        void Open(int64_t fileNum, std::string_view path, Mode mode);
        void Close(int64_t fileNum);
        void CloseAll();
        void Print(int64_t fileNum, const DString &text, bool newline);
        DString ReadLine(int64_t fileNum);
        QBBool Eof(int64_t fileNum);
        int64_t Lof(int64_t fileNum);
        int64_t Loc(int64_t fileNum);

    } // namespace FileIO

} // namespace QBX

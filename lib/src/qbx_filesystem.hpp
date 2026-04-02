#pragma once

#include "qbx64.hpp"

namespace qbx64 {

    void sub_chdir(const String &path);
    void sub_kill(const String &path);
    void sub_open(const String &path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary);
    void sub_close(int32_t fileNum, int32_t all);
    int32_t func_freefile();
    void sub_put(int32_t fileNum, int64_t pos, const String &data, int32_t hasPos);
    String func__startdir();

} // namespace qbx64

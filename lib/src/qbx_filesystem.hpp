#pragma once

#include "qbx64.hpp"

namespace QBC {

    void sub_chdir(const DString &path);
    void sub_kill(const DString &path);
    void sub_open(const DString &path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary);
    void sub_close(int32_t fileNum, int32_t all);
    int32_t func_freefile();
    void sub_put(int32_t fileNum, int64_t pos, const DString &data, int32_t hasPos);
    DString func__startdir();

} // namespace QBC

#pragma once

#include "qbx64.hpp"
#include <string_view>

namespace QBC {

    void sub_chdir(std::string_view path);
    void sub_kill(std::string_view path);
    void sub_open(std::string_view path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary);
    void sub_close(int32_t fileNum, int32_t all);
    int32_t func_freefile();
    void sub_put(int32_t fileNum, int64_t pos, std::string_view data, int32_t hasPos);
    DString func__startdir();
    DString func__os();
    DString func_command();
    DString func_curdir();

    // Populated by the runtime main() from argv.
    extern int __qbc_argc;
    extern char **__qbc_argv;

} // namespace QBC

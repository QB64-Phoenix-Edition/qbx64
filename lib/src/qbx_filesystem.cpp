#include "qbx_filesystem.hpp"
#include "../raylib/include/raylib.h"

namespace QBC {

    void sub_chdir(std::string_view path) {
        const std::string pathText(path);
        TraceLog(LOG_INFO, "Runtime: sub_chdir(%s)", pathText.c_str());
    }

    void sub_kill(std::string_view path) {
        const std::string pathText(path);
        TraceLog(LOG_INFO, "Runtime: sub_kill(%s)", pathText.c_str());
    }

    void sub_open(std::string_view path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary) {
        const std::string pathText(path);
        TraceLog(LOG_INFO, "Runtime: sub_open(%s, %d, %d, %d, %d, %d, %d)", pathText.c_str(), mode, access, lock, fileNum, reclen, isBinary);
    }

    void sub_close(int32_t fileNum, int32_t all) {
        TraceLog(LOG_INFO, "Runtime: sub_close(%d, %d)", fileNum, all);
    }

    int32_t func_freefile() {
        return 1;
    }

    void sub_put(int32_t fileNum, int64_t pos, std::string_view data, int32_t hasPos) {
        TraceLog(LOG_INFO, "Runtime: sub_put(%d, %lld, [string len %ld], %d)", fileNum, pos, static_cast<long>(data.size()), hasPos);
    }

    DString func__startdir() {
        return DString(".");
    }

} // namespace QBC

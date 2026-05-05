#include "qbx_filesystem.hpp"
#include "../raylib/include/raylib.h"

namespace QBC {

    void sub_chdir(const DString &path) {
        TraceLog(LOG_INFO, "Runtime: sub_chdir(%s)", path.Data());
    }

    void sub_kill(const DString &path) {
        TraceLog(LOG_INFO, "Runtime: sub_kill(%s)", path.Data());
    }

    void sub_open(const DString &path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary) {
        TraceLog(LOG_INFO, "Runtime: sub_open(%s, %d, %d, %d, %d, %d, %d)", path.Data(), mode, access, lock, fileNum, reclen, isBinary);
    }

    void sub_close(int32_t fileNum, int32_t all) {
        TraceLog(LOG_INFO, "Runtime: sub_close(%d, %d)", fileNum, all);
    }

    int32_t func_freefile() {
        return 1;
    }

    void sub_put(int32_t fileNum, int64_t pos, const DString &data, int32_t hasPos) {
        TraceLog(LOG_INFO, "Runtime: sub_put(%d, %lld, [string len %ld], %d)", fileNum, pos, data.Length(), hasPos);
    }

    DString func__startdir() {
        return DString(".");
    }

} // namespace QBC

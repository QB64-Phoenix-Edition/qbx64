#pragma once

#include "qbx64.hpp"

namespace qbx64 {

    void sub_end();
    void error(int32_t code);
    bool is_error_pending();
    void evnt(int32_t id, int32_t event, const char *file);
    int32_t func__console();

} // namespace qbx64

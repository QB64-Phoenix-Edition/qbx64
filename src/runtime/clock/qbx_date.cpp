// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_clock.hpp"

#include <chrono>
#include <cstdint>
#include <ctime>
#include <sstream>
#include <string>

namespace QBX {
    namespace Clock {

        DString Date() {
            const auto now = std::chrono::system_clock::now();
            const std::time_t t = std::chrono::system_clock::to_time_t(now);

            std::tm tm{};
#if defined(_WIN32)
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif

            std::ostringstream ss;
            ss.fill('0');
            ss.width(2);
            ss << (tm.tm_mon + 1) << '-';
            ss.width(2);
            ss << tm.tm_mday << '-';
            ss.width(4);
            ss << (tm.tm_year + 1900);

            return DString(ss.str());
        }

    } // namespace Clock
} // namespace QBX

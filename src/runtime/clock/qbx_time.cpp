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

        DString Time() {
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
            ss << tm.tm_hour << ':';
            ss.width(2);
            ss << tm.tm_min << ':';
            ss.width(2);
            ss << tm.tm_sec;

            return DString(ss.str());
        }

    } // namespace Clock
} // namespace QBX

// QB64 runtime compatibility: GetTicks returns milliseconds since start
int64_t GetTicks() {
    return static_cast<int64_t>(QBX::Clock::Uptime() * 1000.0);
}

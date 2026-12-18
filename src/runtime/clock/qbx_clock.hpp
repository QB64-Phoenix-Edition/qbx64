#pragma once

#include "string/qbx_string.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <thread>

namespace QBX {
    namespace Clock {

        DString Date();
        DString Time();

        inline double Uptime() {
            static const auto startTime = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            return std::chrono::duration<double>(now - startTime).count();
        }

        inline void Delay(double seconds) {
            if (seconds > 0.0) {
                std::this_thread::sleep_for(std::chrono::duration<double>(seconds));
            }
        }

        inline double Timer(double accuracy = 0.001) {
            using SystemClock = std::chrono::system_clock;
            const auto now = SystemClock::now();
            const auto epochSeconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
            const auto daySeconds = epochSeconds.count() % 86400;
            const double nowSeconds = std::chrono::duration<double>(now.time_since_epoch()).count();
            const double fractional = nowSeconds - std::floor(nowSeconds);
            double result = static_cast<double>(daySeconds) + fractional;
            if (accuracy > 0.0) {
                result = std::round(result / accuracy) * accuracy;
            }
            return result;
        }

        inline void Limit(double fps) {
            static thread_local double lastTime = 0.0;
            if (fps <= 0.0)
                return;
            const double interval = 1.0 / fps;
            double now = Timer(0.0);
            double elapsed = now - lastTime;
            if (elapsed < interval) {
                Delay(interval - elapsed);
            }
            lastTime = Timer(0.0);
        }

    } // namespace Clock
} // namespace QBX

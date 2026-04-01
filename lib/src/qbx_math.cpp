#include "qbx_math.hpp"
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>

namespace qbx64 {

    double func_rnd(float n) {
        (void)n;
        return (double)std::rand() / RAND_MAX;
    }

    double func_pi(double multiplier) {
        return std::acos(-1.0) * multiplier;
    }

    double func_timer(double accuracy) {
        using Clock = std::chrono::system_clock;
        const auto now = Clock::now();
        const auto epochSeconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
        const auto daySeconds = epochSeconds.count() % 86400;
        const auto fractional =
            std::chrono::duration<double>(now.time_since_epoch()).count() - std::floor(std::chrono::duration<double>(now.time_since_epoch()).count());
        double result = static_cast<double>(daySeconds) + fractional;
        if (accuracy > 0.0) {
            result = std::round(result / accuracy) * accuracy;
        }
        return result;
    }

    void sub_randomize(double seed, int32_t hasSeed) {
        TraceLog(LOG_INFO, "Runtime: sub_randomize(%f, %d)", seed, hasSeed);
        std::srand(hasSeed ? (unsigned int)seed : (unsigned int)std::time(nullptr));
    }

} // namespace qbx64

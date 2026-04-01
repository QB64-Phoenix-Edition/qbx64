#include "qbx_math.hpp"
#include <cstdlib>
#include <ctime>

namespace qbx64 {

double func_rnd(float n) {
    (void)n;
    return (double)std::rand() / RAND_MAX;
}

void sub_randomize(double seed, int32_t hasSeed) {
    TraceLog(LOG_INFO, "Runtime: sub_randomize(%f, %d)", seed, hasSeed);
    std::srand(hasSeed ? (unsigned int)seed : (unsigned int)std::time(nullptr));
}

} // namespace qbx64

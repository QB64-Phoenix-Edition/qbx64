#pragma once

#include "qbx64.hpp"

namespace qbx64 {

    double func_rnd(float n = 1.0f);
    double func_pi(double multiplier = 1.0);
    double func_timer(double accuracy = 0.001);
    void sub_randomize(double seed, int32_t hasSeed);

} // namespace qbx64

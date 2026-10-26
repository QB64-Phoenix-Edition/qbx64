#pragma once

#include "qbx_string.hpp"

#include <cstdint>

namespace QBX {

    namespace MBF {
        // Conversions return 0 on success, 1 on overflow (to raise Illegal Function Call)
        int32_t IEEEToMSBinSingle(float src, void *dest);
        int32_t MSBinToIEEESingle(const void *src, float *dest);

        int32_t IEEEToMSBinDouble(double src, void *dest);
        int32_t MSBinToIEEEDouble(const void *src, double *dest);
    } // namespace MBF

} // namespace QBX

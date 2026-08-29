#include "qbx_mbf.hpp"

#include <cstring>

namespace QBX {

    namespace MBF {

        int32_t MSBinToIEEESingle(const void* src, float* dest) {
            const unsigned char* msbin = static_cast<const unsigned char*>(src);
            unsigned char ieee[4];
            unsigned char sign = 0x00;
            unsigned char ieee_exp = 0x00;
            
            sign = msbin[2] & 0x80;
            
            for (int i = 0; i < 4; i++) ieee[i] = 0;
            
            if (msbin[3] == 0) {
                *dest = 0.0f;
                return 0;
            }
            
            ieee[3] |= sign;
            ieee_exp = msbin[3] - 2;
            
            ieee[3] |= ieee_exp >> 1;
            ieee[2] |= ieee_exp << 7;
            ieee[2] |= msbin[2] & 0x7f;
            ieee[1] = msbin[1];
            ieee[0] = msbin[0];
            
            std::memcpy(dest, ieee, 4);
            return 0;
        }

        int32_t IEEEToMSBinSingle(float src, void* dest) {
            unsigned char ieee[4];
            std::memcpy(ieee, &src, 4);
            unsigned char* msbin = static_cast<unsigned char*>(dest);
            unsigned char sign = 0x00;
            unsigned char msbin_exp = 0x00;
            
            sign = ieee[3] & 0x80;
            msbin_exp |= ieee[3] << 1;
            msbin_exp |= ieee[2] >> 7;
            
            if (msbin_exp == 0xfe) return 1; // Overflow
            
            msbin_exp += 2;
            
            for (int i = 0; i < 4; i++) msbin[i] = 0;
            
            if (ieee[3] == 0 && ieee[2] == 0 && ieee[1] == 0 && ieee[0] == 0) {
                 return 0;
            }

            msbin[3] = msbin_exp;
            msbin[2] |= sign;
            msbin[2] |= ieee[2] & 0x7f;
            msbin[1] = ieee[1];
            msbin[0] = ieee[0];
            
            return 0;
        }

        int32_t MSBinToIEEEDouble(const void* src, double* dest) {
            unsigned char msbin[8];
            unsigned char ieee[8];
            unsigned char sign = 0x00;
            uint32_t ieee_exp = 0x0000;
            
            std::memcpy(msbin, src, 8);
            sign = msbin[6] & 0x80;
            
            for (int i = 0; i < 8; i++) ieee[i] = 0;
            
            if (msbin[7] == 0) {
                *dest = 0.0;
                return 0;
            }
            
            ieee[7] |= sign;
            ieee_exp = msbin[7] - 128 - 1 + 1023;
            
            ieee[7] |= ieee_exp >> 4;
            ieee[6] |= ieee_exp << 4;
            
            for (int i = 6; i > 0; i--) {
                msbin[i] <<= 1;
                msbin[i] |= msbin[i - 1] >> 7;
            }
            msbin[0] <<= 1;
            
            for (int i = 6; i > 0; i--) {
                ieee[i] |= msbin[i] >> 4;
                ieee[i - 1] |= msbin[i] << 4;
            }
            ieee[0] |= msbin[0] >> 4;
            
            if (msbin[0] & 0x0f) return 1;
            
            std::memcpy(dest, ieee, 8);
            return 0;
        }

        int32_t IEEEToMSBinDouble(double src, void* dest) {
            unsigned char ieee[8];
            unsigned char* msbin = static_cast<unsigned char*>(dest);
            unsigned char sign = 0x00;
            unsigned char any_on = 0x00;
            uint32_t msbin_exp = 0x0000;
            
            std::memcpy(ieee, &src, 8);
            std::memset(msbin, 0, 8);
            
            for (int i = 0; i < 8; i++) any_on |= ieee[i];
            if (!any_on) return 0;
            
            sign = ieee[7] & 0x80;
            msbin[6] |= sign;
            msbin_exp = (static_cast<unsigned>(ieee[7] & 0x7f)) << 4;
            msbin_exp += ieee[6] >> 4;
            
            msbin_exp = msbin_exp - 0x3ff + 0x80 + 1;
            if ((msbin_exp & 0xff00) != 0) return 1;
            
            msbin[7] = msbin_exp;
            
            ieee[6] &= 0x0f;
            for (int i = 6; i > 0; i--) {
                msbin[i] |= ieee[i] << 3;
                msbin[i] |= ieee[i - 1] >> 5;
            }
            
            msbin[0] |= ieee[0] << 3;
            
            return 0;
        }

    }

}

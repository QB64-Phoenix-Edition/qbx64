// QBX64 Runtime - Legacy MS-DOS Compatibility Routines
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_error.hpp"
#include "qbx_system.hpp"
#include <cstdint>

#if defined(_WIN32)
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#elif defined(__APPLE__)
#    include <mach/mach.h>
#else
#    include <unistd.h>
#endif

// Forward / local definitions of QuickBASIC register structures
// matching TYPE RegType and TYPE RegTypeX from qb.bi.
// These types match the layout and mangled struct names emitted by the compiler.
struct TYPE_REGTYPE {
    int16_t mbr_AX{};
    int16_t mbr_BX{};
    int16_t mbr_CX{};
    int16_t mbr_DX{};
    int16_t mbr_BP{};
    int16_t mbr_SI{};
    int16_t mbr_DI{};
    int16_t mbr_FLAGS{};
};

struct TYPE_REGTYPEX {
    int16_t mbr_AX{};
    int16_t mbr_BX{};
    int16_t mbr_CX{};
    int16_t mbr_DX{};
    int16_t mbr_BP{};
    int16_t mbr_SI{};
    int16_t mbr_DI{};
    int16_t mbr_FLAGS{};
    int16_t mbr_DS{};
    int16_t mbr_ES{};
};

void SUB_INTERRUPT(int16_t &intnum, TYPE_REGTYPE &inreg, TYPE_REGTYPE &outreg) {
    (void)intnum;
    (void)inreg;
    (void)outreg;
    QBX::Error::Raise(QBX::Error::Code::FeatureRemoved);
}

void SUB_INTERRUPTX(int16_t &intnum, TYPE_REGTYPEX &inreg, TYPE_REGTYPEX &outreg) {
    (void)intnum;
    (void)inreg;
    (void)outreg;
    QBX::Error::Raise(QBX::Error::Code::FeatureRemoved);
}

namespace QBX {
    namespace System {

        namespace {
            float QueryAvailableMemoryBytes() {
#if defined(_WIN32)
                MEMORYSTATUSEX ms{};
                ms.dwLength = sizeof(ms);
                if (::GlobalMemoryStatusEx(&ms)) {
                    return static_cast<float>(ms.ullAvailPhys);
                }
#elif defined(__APPLE__)
                vm_statistics64_data_t vmStats{};
                mach_msg_type_number_t infoCount = HOST_VM_INFO64_COUNT;
                if (::host_statistics64(::mach_host_self(), HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&vmStats), &infoCount) == KERN_SUCCESS) {
                    const uint64_t avail =
                        (static_cast<uint64_t>(vmStats.free_count) + static_cast<uint64_t>(vmStats.inactive_count)) * static_cast<uint64_t>(vm_page_size);
                    return static_cast<float>(avail);
                }
#else
                const long pages = ::sysconf(_SC_AVPHYS_PAGES);
                const long pageSize = ::sysconf(_SC_PAGESIZE);
                if (pages > 0 && pageSize > 0) {
                    return static_cast<float>(static_cast<uint64_t>(pages) * static_cast<uint64_t>(pageSize));
                }
#endif
                return 0.0f;
            }
        } // namespace

        float Fre(double /*arg*/) {
            return QueryAvailableMemoryBytes();
        }

        float Fre(const DString & /*arg*/) {
            return QueryAvailableMemoryBytes();
        }

    } // namespace System
} // namespace QBX

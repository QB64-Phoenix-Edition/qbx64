// QBX64 Runtime - Legacy MS-DOS Compatibility Routines
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_error.hpp"
#include <cstdint>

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

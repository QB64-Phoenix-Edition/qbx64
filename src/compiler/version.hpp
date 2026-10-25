// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include <cstdint>

namespace QBC {

    static inline constexpr uint32_t VersionMajor = 0;
    static inline constexpr uint32_t VersionMinor = 2;
    static inline constexpr uint32_t VersionRevision = 17;
    static inline constexpr auto VersionString = "0.2.17";

    // Modern QB64-PE baseline compatibility version
    static inline constexpr uint32_t Qb64PeVersionMajor = 4;
    static inline constexpr uint32_t Qb64PeVersionMinor = 7;
    static inline constexpr uint32_t Qb64PeVersionRevision = 0;
    static inline constexpr auto Qb64PeVersionString = "4.7.0";

} // namespace QBC

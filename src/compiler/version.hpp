// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#define QBC_VERSION_MAJOR 4
#define QBC_VERSION_MINOR 7
#define QBC_VERSION_REVISION 14
#define QBC_VERSION_BUILD 0

#define QBC_VERSION_STR_HELPER(x) #x
#define QBC_VERSION_STR(x) QBC_VERSION_STR_HELPER(x)
#define QBC_VERSION_STRING QBC_VERSION_STR(QBC_VERSION_MAJOR) "." QBC_VERSION_STR(QBC_VERSION_MINOR) "." QBC_VERSION_STR(QBC_VERSION_REVISION)
#define QBC_FILE_VERSION_STRING QBC_VERSION_STRING "." QBC_VERSION_STR(QBC_VERSION_BUILD)

#define QBC_COMPANY_NAME "QB64 Phoenix Edition Team"
#define QBC_PRODUCT_NAME "QBX64"
#define QBC_LEGAL_COPYRIGHT "Copyright (c) 2026, QB64 Phoenix Edition Team"

#ifndef RC_INVOKED

#    include <cstdint>

namespace QBC {

    static inline constexpr uint32_t VersionMajor = QBC_VERSION_MAJOR;
    static inline constexpr uint32_t VersionMinor = QBC_VERSION_MINOR;
    static inline constexpr uint32_t VersionRevision = QBC_VERSION_REVISION;
    static inline constexpr uint32_t VersionBuild = QBC_VERSION_BUILD;
    static inline constexpr auto VersionString = QBC_VERSION_STRING;

} // namespace QBC

#endif

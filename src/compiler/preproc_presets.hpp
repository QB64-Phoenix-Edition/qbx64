// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace QBC {

    [[nodiscard]] constexpr int32_t PreprocBoolean(bool value) {
        return value ? -1 : 0;
    }

    enum class PreprocPreset : uint8_t {
        True,
        False,
        Windows,
        Linux,
        MacOS,
        Bit32,
        Bit64,
        Arm,
        Qbx64,
        Qb64Pe,
        Version,
        Align,
        ArraysDynamic,
        Asserts,
        AssertsConsole,
        Checking,
        ConsoleMode,
        Debug,
        ErrorLocation,
        Explicit,
        ExplicitArray,
        Resize,
        ResizeMode,
        ScreenHide,
        Sockets,
        Count,
    };

    enum class PreprocConsoleMode : int32_t { None = 0, Enabled = 1, Only = 2 };
    enum class PreprocResizeMode : int32_t { Off = 0, On = 1, Stretch = 2, Smooth = 3 };
    enum class PreprocPresetKind : uint8_t { Boolean, Integer, Version };
    enum class PreprocHostOS : uint8_t { Windows, Linux, MacOS, Other };

#if defined(_WIN32)
    inline constexpr auto PreprocHost = PreprocHostOS::Windows;
#elif defined(__APPLE__)
    inline constexpr auto PreprocHost = PreprocHostOS::MacOS;
#elif defined(__linux__)
    inline constexpr auto PreprocHost = PreprocHostOS::Linux;
#else
    inline constexpr auto PreprocHost = PreprocHostOS::Other;
#endif

#if defined(__aarch64__) || defined(_M_ARM64) || defined(__arm__) || defined(_M_ARM)
    inline constexpr bool PreprocHostIsArm = true;
#else
    inline constexpr bool PreprocHostIsArm = false;
#endif

    struct PreprocPresetInfo {
        std::string_view name;
        PreprocPresetKind kind;
        int32_t initialInteger;
    };

    [[nodiscard]] constexpr PreprocPresetInfo BooleanPreset(std::string_view name, bool initial = false) {
        return {name, PreprocPresetKind::Boolean, PreprocBoolean(initial)};
    }

    // Indexed by PreprocPreset. Aliases share the canonical entry and its value.
    inline constexpr std::array PreprocPresets = {
        BooleanPreset("TRUE", true),
        BooleanPreset("FALSE"),
        BooleanPreset("WINDOWS", PreprocHost == PreprocHostOS::Windows),
        BooleanPreset("LINUX", PreprocHost == PreprocHostOS::Linux),
        BooleanPreset("MACOS", PreprocHost == PreprocHostOS::MacOS),
        BooleanPreset("32BIT", sizeof(void *) == 4),
        BooleanPreset("64BIT", sizeof(void *) == 8),
        BooleanPreset("_ARM_", PreprocHostIsArm),
        BooleanPreset("_QBX64_", true),
        BooleanPreset("_QB64PE_", true),
        PreprocPresetInfo{"VERSION", PreprocPresetKind::Version, 0},
        BooleanPreset("_ALIGN_"),
        BooleanPreset("_ARRAYS_DYNAMIC_"),
        BooleanPreset("_ASSERTS_"),
        BooleanPreset("_ASSERTS_CONSOLE_"),
        BooleanPreset("_CHECKING_", true),
        PreprocPresetInfo{"_CONSOLE_MODE_", PreprocPresetKind::Integer, static_cast<int32_t>(PreprocConsoleMode::None)},
        BooleanPreset("_DEBUG_"),
        BooleanPreset("_ERRORLOCATION_"),
        BooleanPreset("_EXPLICIT_"),
        BooleanPreset("_EXPLICITARRAY_"),
        BooleanPreset("_RESIZE_"),
        PreprocPresetInfo{"_RESIZE_MODE_", PreprocPresetKind::Integer, static_cast<int32_t>(PreprocResizeMode::Off)},
        BooleanPreset("_SCREENHIDE_"),
        BooleanPreset("_SOCKETS_"),
    };
    static_assert(PreprocPresets.size() == static_cast<std::size_t>(PreprocPreset::Count));

    struct PreprocPresetAlias {
        std::string_view name;
        PreprocPreset preset;
    };

    inline constexpr std::array PreprocPresetAliases = {
        PreprocPresetAlias{"WIN", PreprocPreset::Windows},
        PreprocPresetAlias{"MAC", PreprocPreset::MacOS},
        PreprocPresetAlias{"MACOSX", PreprocPreset::MacOS},
        PreprocPresetAlias{"_CONSOLE_", PreprocPreset::ConsoleMode},
    };

    [[nodiscard]] constexpr std::optional<PreprocPreset> FindPreprocPreset(std::string_view upperName) {
        for (std::size_t i = 0; i < PreprocPresets.size(); ++i) {
            if (PreprocPresets[i].name == upperName) {
                return static_cast<PreprocPreset>(i);
            }
        }
        for (const auto &alias : PreprocPresetAliases) {
            if (alias.name == upperName) {
                return alias.preset;
            }
        }
        return std::nullopt;
    }

} // namespace QBC

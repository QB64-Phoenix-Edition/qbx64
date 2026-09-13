// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// QBX64 compile-time constant helpers used by EvalConstExpr.
// These live in the QBX::Const namespace so they do not conflict with the
// runtime implementations in libqbx64.a when the compiler is embedded into
// the IDE.

// They intentionally implement only the parts of the runtime that are needed
// to fold CONST expressions and simple built-in calls at compile time.

#include <cstdint>
#include <string>

namespace QBX {

    namespace Const {

        namespace String {

            inline std::string Chr(int32_t code) {
                return std::string(1, static_cast<char>(code));
            }

            inline int32_t Asc(const std::string &s, int32_t pos = 1) {
                if (pos < 1 || pos > static_cast<int32_t>(s.size())) {
                    return 0;
                }
                return static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]);
            }

        } // namespace String

        namespace Graphics {

            inline uint32_t RGB(int32_t r, int32_t g, int32_t b, int32_t a = 255) {
                return (static_cast<uint32_t>(a & 0xFF) << 24) | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
                       static_cast<uint32_t>(b & 0xFF);
            }

            inline uint32_t RGBA(int32_t r, int32_t g, int32_t b, int32_t a) {
                return RGB(r, g, b, a);
            }

            inline int32_t Red(uint32_t color) {
                return static_cast<int32_t>((color >> 16) & 0xFF);
            }

            inline int32_t Green(uint32_t color) {
                return static_cast<int32_t>((color >> 8) & 0xFF);
            }

            inline int32_t Blue(uint32_t color) {
                return static_cast<int32_t>(color & 0xFF);
            }

            inline int32_t Alpha(uint32_t color) {
                return static_cast<int32_t>((color >> 24) & 0xFF);
            }

            // Image-handle variants: at compile time the image handle is treated as a
            // screen mode for _NEWIMAGE(1, 1, handle). Mode 0 (the console/text mode used
            // in CONST contexts) has a default palette with black, opaque entries, so red,
            // green and blue are 0 and alpha is 255. All other modes fall back to the
            // 32-bit interpretation of the color value.
            inline int32_t Red(uint32_t color, int64_t imageHandle) {
                if (imageHandle == 0) {
                    return 0;
                }
                return Red(color);
            }

            inline int32_t Green(uint32_t color, int64_t imageHandle) {
                if (imageHandle == 0) {
                    return 0;
                }
                return Green(color);
            }

            inline int32_t Blue(uint32_t color, int64_t imageHandle) {
                if (imageHandle == 0) {
                    return 0;
                }
                return Blue(color);
            }

            inline int32_t Alpha(uint32_t color, int64_t imageHandle) {
                if (imageHandle == 0) {
                    return 255;
                }
                return Alpha(color);
            }

        } // namespace Graphics

    } // namespace Const

} // namespace QBX

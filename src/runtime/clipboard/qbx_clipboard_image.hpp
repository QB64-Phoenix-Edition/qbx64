#pragma once

#include "graphics/qbx_color.hpp"

#include <string>

namespace QBX {
    namespace System {
        namespace detail {
            // Platform-specific clipboard helpers.
            //
            // SetClipboardImageNative takes ownership of the given 32-bit BGRA
            // QBX Image and attempts to place it on the OS clipboard. The Image
            // is released when the function returns.
            bool SetClipboardImageNative(Image image);

            // GetClipboardImageNative returns a 32-bit BGRA QBX Image from the
            // OS clipboard. The returned Image owns its pixel buffer.
            Image GetClipboardImageNative();

            // GetClipboardTextNative returns the current OS clipboard text as a
            // UTF-8 string, or an empty string if no text is available.
            std::string GetClipboardTextNative();

            // SetClipboardTextNative places the given UTF-8 string on the OS
            // clipboard. Returns true on success.
            bool SetClipboardTextNative(const std::string &text);
        } // namespace detail
    } // namespace System
} // namespace QBX

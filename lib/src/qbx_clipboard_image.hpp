#pragma once

#include "../external/raylib/include/raylib.h"

#include <string>

namespace QBX {
    namespace System {
        namespace detail {
            // Platform-specific clipboard helpers.
            //
            // SetClipboardImageNative takes ownership of the given 32-bit BGRA
            // Raylib-style Image and attempts to place it on the OS clipboard.
            // It must free the pixel buffer (with std::free) before returning,
            // regardless of success or failure.
            bool SetClipboardImageNative(Image image);

            // GetClipboardImageNative returns a 32-bit BGRA Raylib-style Image
            // from the OS clipboard. The caller is responsible for freeing the
            // pixel buffer with std::free/QBX::FreeImageData.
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

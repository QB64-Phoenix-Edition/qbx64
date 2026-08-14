#pragma once

#include "../external/raylib/include/raylib.h"

namespace QBX {
    namespace System {
        namespace detail {
            // Platform-specific image-to-clipboard helper.
            //
            // Takes ownership of the given Raylib Image and attempts to place it
            // on the OS clipboard. The image is expected to be 32-bit BGRA in a
            // PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 layout (which is how QBX stores
            // its images). Each platform implementation may reformat the data as
            // needed and must free the pixel buffer (with std::free) before
            // returning, regardless of success or failure.
            bool SetClipboardImageNative(Image image);
        } // namespace detail
    } // namespace System
} // namespace QBX

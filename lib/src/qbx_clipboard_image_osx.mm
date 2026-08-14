// macOS image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).

#include "qbx_clipboard_image.hpp"

#include "../external/raylib/include/raylib.h"

#ifdef __APPLE__

#include <AppKit/AppKit.h>

#include <cstdint>
#include <vector>

namespace QBX {
    namespace System {
        namespace detail {

            bool SetClipboardImageNative(Image image) {
                if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
                    if (image.data != nullptr) {
                        UnloadImage(image);
                    }
                    return false;
                }

                if (image.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                }

                @autoreleasepool {
                    NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];

                    // The image is 32-bit BGRA with alpha as the last byte
                    // (little-endian 0xAARRGGBB). NSBitmapImageRep uses
                    // NSBitmapFormatThirtyTwoBitLittleEndian with alpha-last.
                    NSBitmapFormat bitmapFormat = NSBitmapFormatThirtyTwoBitLittleEndian |
                                                  NSBitmapFormatAlphaNonpremultiplied;

                    unsigned char *planes[1] = {static_cast<unsigned char *>(image.data)};

                    NSBitmapImageRep *bitmap =
                        [[NSBitmapImageRep alloc]
                            initWithBitmapDataPlanes:planes
                                          pixelsWide:image.width
                                          pixelsHigh:image.height
                                       bitsPerSample:8
                                     samplesPerPixel:4
                                            hasAlpha:YES
                                            isPlanar:NO
                                      colorSpaceName:NSDeviceRGBColorSpace
                                        bitmapFormat:bitmapFormat
                                         bytesPerRow:image.width * 4
                                        bitsPerPixel:32];

                    if (!bitmap) {
                        UnloadImage(image);
                        return false;
                    }

                    NSData *data = bitmap.TIFFRepresentation;
                    if (!data) {
                        UnloadImage(image);
                        return false;
                    }

                    bool result = false;
                    if ([pasteboard clearContents] &&
                        [pasteboard setData:data forType:NSPasteboardTypeTIFF]) {
                        result = true;
                    }

                    UnloadImage(image);
                    return result;
                }
            }

        } // namespace detail
    } // namespace System
} // namespace QBX

#endif // __APPLE__

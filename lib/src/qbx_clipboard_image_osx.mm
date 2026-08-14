// macOS image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).

#include "qbx_clipboard_image.hpp"

#include "../external/raylib/include/raylib.h"
#include "graphics/stb/stb_image.h"

#ifdef __APPLE__

#include <AppKit/AppKit.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace QBX {
    namespace System {
        namespace detail {

            std::string GetClipboardTextNative() {
                @autoreleasepool {
                    NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];
                    NSString *text = [pasteboard stringForType:NSPasteboardTypeString];
                    if (text != nil) {
                        const char *utf8 = [text UTF8String];
                        if (utf8 != nullptr) {
                            return std::string(utf8);
                        }
                    }
                }
                return {};
            }

            bool SetClipboardTextNative(const std::string &text) {
                @autoreleasepool {
                    NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];
                    NSString *nsString = [NSString stringWithUTF8String:text.c_str()];
                    if ([pasteboard clearContents] &&
                        [pasteboard setString:nsString forType:NSPasteboardTypeString]) {
                        return true;
                    }
                }
                return false;
            }

            Image GetClipboardImageNative() {
                @autoreleasepool {
                    NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];

                    NSArray *types = @[
                        NSPasteboardTypePNG,
                        @"public.png",
                        NSPasteboardTypeJPEG,
                        @"public.jpeg"
                    ];

                    NSData *data = [pasteboard dataForType:[pasteboard availableTypeFromArray:types]];
                    if (data == nil || data.length == 0) {
                        return Image{};
                    }

                    std::vector<uint8_t> buffer;
                    buffer.resize(data.length);
                    std::memcpy(buffer.data(), data.bytes, data.length);

                    int width = 0;
                    int height = 0;
                    unsigned char *pixels = stbi_load_from_memory(
                        buffer.data(), static_cast<int>(buffer.size()), &width, &height, nullptr, 4);
                    if (pixels == nullptr) {
                        return Image{};
                    }

                    Image img{};
                    img.data = pixels;
                    img.width = width;
                    img.height = height;
                    img.mipmaps = 1;
                    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                    return img;
                }
            }

            bool SetClipboardImageNative(Image image) {
                if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
                    if (image.data != nullptr) {
                        std::free(image.data);
                        image.data = nullptr;
                    }
                    return false;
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
                        std::free(image.data);
                        image.data = nullptr;
                        return false;
                    }

                    NSData *data = bitmap.TIFFRepresentation;
                    if (!data) {
                        std::free(image.data);
                        image.data = nullptr;
                        return false;
                    }

                    bool result = false;
                    if ([pasteboard clearContents] &&
                        [pasteboard setData:data forType:NSPasteboardTypeTIFF]) {
                        result = true;
                    }

                    std::free(image.data);
                    image.data = nullptr;
                    return result;
                }
            }

        } // namespace detail
    } // namespace System
} // namespace QBX

#endif // __APPLE__

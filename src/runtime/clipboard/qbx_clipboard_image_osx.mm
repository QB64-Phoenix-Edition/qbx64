// macOS image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).

#include "qbx_clipboard_image.hpp"

#include "graphics/stb/stb_image.h"

#ifdef __APPLE__

#include <AppKit/AppKit.h>

#include <cstdint>
#include <cstring>
#include <memory>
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
      NSPasteboardTypePNG, NSPasteboardTypeTIFF, @"public.png", @"public.jpeg"
    ];

    NSData *data =
        [pasteboard dataForType:[pasteboard availableTypeFromArray:types]];
    if (data == nil || data.length == 0) {
      return Image{};
    }

    NSData *loadData = data;
    NSBitmapImageRep *rep = [NSBitmapImageRep imageRepWithData:data];
    if (rep != nil) {
      NSData *pngRep =
          [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
      if (pngRep != nil) {
        loadData = pngRep;
      }
    }

    std::vector<uint8_t> buffer;
    buffer.resize(loadData.length);
    std::memcpy(buffer.data(), loadData.bytes, loadData.length);

    int width = 0;
    int height = 0;
    unsigned char *pixels =
        stbi_load_from_memory(buffer.data(), static_cast<int>(buffer.size()),
                              &width, &height, nullptr, 4);
    if (pixels == nullptr) {
      return Image{};
    }

    Image img{};
    img.data = pixels;
    img.width = width;
    img.height = height;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    img.owner = std::shared_ptr<void>(pixels, stbi_image_free);
    return img;
  }
}

bool SetClipboardImageNative(Image image) {
  if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
    return false;
  }

  @autoreleasepool {
    NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];

    const std::size_t numPixels =
        static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height);
    std::vector<uint8_t> rgba(numPixels * 4);
    const uint8_t *src = static_cast<const uint8_t *>(image.data);
    for (std::size_t i = 0; i < numPixels; ++i) {
      rgba[i * 4 + 0] = src[i * 4 + 2]; // R
      rgba[i * 4 + 1] = src[i * 4 + 1]; // G
      rgba[i * 4 + 2] = src[i * 4 + 0]; // B
      rgba[i * 4 + 3] = src[i * 4 + 3]; // A
    }

    unsigned char *planes[1] = {rgba.data()};
    NSBitmapImageRep *bitmap =
        [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:planes
                                                pixelsWide:image.width
                                                pixelsHigh:image.height
                                             bitsPerSample:8
                                           samplesPerPixel:4
                                                  hasAlpha:YES
                                                  isPlanar:NO
                                            colorSpaceName:NSDeviceRGBColorSpace
                                              bitmapFormat:NSBitmapFormatAlphaNonpremultiplied
                                               bytesPerRow:image.width * 4
                                              bitsPerPixel:32];

    if (!bitmap) {
      return false;
    }

    NSData *pngData =
        [bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    NSData *tiffData = bitmap.TIFFRepresentation;
    [bitmap release];

    if (!pngData && !tiffData) {
      return false;
    }

    [pasteboard clearContents];
    bool result = false;
    if (pngData && [pasteboard setData:pngData forType:NSPasteboardTypePNG]) {
      result = true;
    }
    if (tiffData && [pasteboard setData:tiffData forType:NSPasteboardTypeTIFF]) {
      result = true;
    }

    return result;
  }
}

} // namespace detail
} // namespace System
} // namespace QBX

#endif // __APPLE__

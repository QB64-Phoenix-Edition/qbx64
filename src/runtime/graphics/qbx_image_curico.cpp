// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

//-----------------------------------------------------------------------------------------------------
// Windows Cursor & Icon (ICO/CUR) loader for QBX64
//
// Adapted from the QB64-PE curico loader by a740g (og/qb64pe/internal/c/parts/video/image/sg_curico).
// Rewritten to return a Renderer Image using the C standard library memory allocators.
//-----------------------------------------------------------------------------------------------------

#include "qbx_color.hpp"

#include "graphics/stb/stb_image.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#undef TraceLog
#define TraceLog(level, fmt, ...)                                                                                                                              \
    do {                                                                                                                                                       \
        if ((level) >= LOG_WARNING) {                                                                                                                          \
            std::fprintf(stderr, fmt "\n" __VA_OPT__(, ) __VA_ARGS__);                                                                                         \
        }                                                                                                                                                      \
    } while (0)

namespace QBX {

    namespace {

        static inline constexpr int32_t Scale5To8(int32_t v) {
            return (v << 3) | (v >> 2);
        }

        static inline constexpr int32_t Scale6To8(int32_t v) {
            return (v << 2) | (v >> 4);
        }

        class CurIcoImage {
            class Stream {
                const uint8_t *buffer;
                size_t size;
                size_t cursor;

                auto Read(uint8_t *data, size_t dataSize) {
                    auto bytesToRead = std::min(dataSize, size - cursor);

                    if (bytesToRead > 0) {
                        std::copy(buffer + cursor, buffer + cursor + bytesToRead, data);
                        cursor += bytesToRead;
                    }

                    return bytesToRead;
                }

              public:
                Stream(const uint8_t *data, size_t dataSize) : buffer(data), size(dataSize), cursor(0) {}

                auto IsEOF() const {
                    return cursor >= size;
                }

                auto GetSize() const {
                    return size;
                }

                auto GetPosition() const {
                    return cursor;
                }

                void Seek(size_t position) {
                    if (position <= size)
                        cursor = position;
                    else
                        throw std::runtime_error("Failed to seek to position " + std::to_string(position) + " of " + std::to_string(size));
                }

                template <typename T> T Read() {
                    T value = T();

                    if (Read(reinterpret_cast<uint8_t *>(&value), sizeof(T)) != sizeof(T))
                        throw std::runtime_error("Failed to read " + std::to_string(sizeof(T)) + " byte(s) from position " + std::to_string(cursor) + " of " +
                                                 std::to_string(size));

                    return value;
                }

                auto GetData() {
                    return buffer + cursor;
                }
            };

            enum class Type : uint16_t {
                Icon = 1,
                Cursor,
            };

            struct Header {
                uint16_t reserved;
                Type type;
                uint16_t count;

                Header() : reserved(0), type(Type::Icon), count(0) {}

                Header(Type type) : reserved(0), type(type), count(0) {}

                Header(Stream &stream) {
                    ReadFromStream(stream);
                }

                auto IsValid() {
                    return reserved == 0 && (type == Type::Icon || type == Type::Cursor) && count > 0;
                }

                static auto GetStructSize() noexcept {
                    return 6;
                } // sizeof(Header)

                void ReadFromStream(Stream &stream) {
                    reserved = stream.Read<uint16_t>();
                    type = Type(stream.Read<uint16_t>());
                    count = stream.Read<uint16_t>();
                }
            };

            struct DirectoryEntry {
                uint8_t width;
                uint8_t height;
                uint8_t colorCount;
                uint8_t reserved;
                uint16_t planes_xHotspot;
                uint16_t bitCount_yHotspot;
                uint32_t bytesInRes;
                uint32_t imageOffset;

                DirectoryEntry() : width(0), height(0), colorCount(0), reserved(0), planes_xHotspot(0), bitCount_yHotspot(0), bytesInRes(0), imageOffset(0) {}

                static auto GetStructSize() noexcept {
                    return 16;
                } // sizeof(DirectoryEntry)

                void ReadFromStream(Stream &stream) {
                    width = stream.Read<uint8_t>();
                    height = stream.Read<uint8_t>();
                    colorCount = stream.Read<uint8_t>();
                    reserved = stream.Read<uint8_t>();
                    planes_xHotspot = stream.Read<uint16_t>();
                    bitCount_yHotspot = stream.Read<uint16_t>();
                    bytesInRes = stream.Read<uint32_t>();
                    imageOffset = stream.Read<uint32_t>();
                }
            };

            struct BmpInfoHeader {
                uint32_t structSize;
                int32_t width;
                int32_t height;
                uint16_t planes;
                uint16_t bitCount;
                uint32_t compression;
                uint32_t sizeImage;
                int32_t xPelsPerMeter;
                int32_t yPelsPerMeter;
                uint32_t clrUsed;
                uint32_t clrImportant;

                BmpInfoHeader()
                    : structSize(sizeof(BmpInfoHeader)), width(0), height(0), planes(0), bitCount(0), compression(0), sizeImage(0), xPelsPerMeter(0),
                      yPelsPerMeter(0), clrUsed(0), clrImportant(0) {}

                BmpInfoHeader(uint32_t width, uint32_t height, uint32_t bpp)
                    : structSize(sizeof(BmpInfoHeader)), width(static_cast<int32_t>(width)), height(static_cast<int32_t>(height)), planes(0), bitCount(0),
                      compression(0), sizeImage(width * height * bpp / 8), xPelsPerMeter(0), yPelsPerMeter(0), clrUsed(0), clrImportant(0) {}

                static auto GetStructSize() noexcept {
                    return 40u;
                } // sizeof(BmpInfoHeader)

                void ReadFromStream(Stream &stream) {
                    structSize = stream.Read<uint32_t>();
                    width = stream.Read<int32_t>();
                    height = stream.Read<int32_t>();
                    planes = stream.Read<uint16_t>();
                    bitCount = stream.Read<uint16_t>();
                    compression = stream.Read<uint32_t>();
                    sizeImage = stream.Read<uint32_t>();
                    xPelsPerMeter = stream.Read<int32_t>();
                    yPelsPerMeter = stream.Read<int32_t>();
                    clrUsed = stream.Read<uint32_t>();
                    clrImportant = stream.Read<uint32_t>();
                }
            };

            // BGRA color class. Constructor takes (blue, green, red, alpha).
            struct Color {
                uint32_t value = 0;

                Color() = default;

                Color(uint32_t v) : value(v) {}

                Color(uint8_t b, uint8_t g, uint8_t r, uint8_t a = 0xFFu) : value(PackColor(r, g, b, a)) {}
            };

            class Palette {
                std::vector<Color> palette;

              public:
                Palette() = default;

                Palette(size_t size) {
                    Resize(size);
                }

                Palette(Stream &input, size_t size) {
                    ReadFromStream(input, size);
                }

                auto GetSize() {
                    return palette.size();
                }

                auto GetColor(size_t index) {
                    return palette[index];
                }

                void SetColor(size_t index, Color value) {
                    palette[index] = value;
                }

                void Resize(size_t size) {
                    if (size > 256)
                        throw std::runtime_error("Unsupported palette size: " + std::to_string(size));

                    palette.resize(size);
                }

                void ReadFromStream(Stream &input, size_t size) {
                    Resize(size);

                    for (size_t i = 0; i < palette.size(); i++) {
                        // DIB palette entries are stored as B, G, R, (A/reserved)
                        const uint8_t blue = input.Read<uint8_t>();
                        const uint8_t green = input.Read<uint8_t>();
                        const uint8_t red = input.Read<uint8_t>();
                        input.Read<uint8_t>(); // reserved / alpha

                        palette[i] = Color(blue, green, red, 255);
                    }
                }
            };

            static constexpr inline auto CalculateStride(int width, int bpp) {
                return ((width * bpp + 31) >> 5) << 2;
            }

            static void MaskToAlpha(const uint8_t *mask, uint32_t *dst, int width, int height) {
                auto stride = CalculateStride(width, 1); // stride in bytes for 1bpp DIB mask

                TraceLog(LOG_INFO, "CUR/ICO: mask width = %d, height = %d, stride = %d", width, height, stride);

                for (auto y = 0; y < height; y++, mask += stride) {
                    for (auto x = 0; x < width; x++) {
                        // A black pixel in the mask means that the corresponding pixel in the image is copied (opaque)
                        *dst = SetColorAlpha(*dst, (static_cast<uint8_t>(~(mask[x >> 3] >> (7 - (x & 7)))) & 0x1) * 0xff);
                        ++dst;
                    }
                }
            }

            static void FlipVertically(uint32_t *image, int width, int height) {
                auto halfHeight = height >> 1;

                TraceLog(LOG_INFO, "CUR/ICO: flip width = %d, height = %d, halfHeight = %d", width, height, halfHeight);

                for (auto y = 0; y < halfHeight; y++) {
                    auto topRow = image + y * width;
                    auto bottomRow = image + (height - y - 1) * width;

                    // Swap the top row with the bottom row
                    std::swap_ranges(topRow, topRow + width, bottomRow);
                }
            }

          public:
            CurIcoImage() = default;

            ~CurIcoImage() = default;

            bool LoadFromMemory(const void *in_data, size_t in_dataSize, Image &outImage) {
                if (!in_data || !in_dataSize) {
                    TraceLog(LOG_WARNING, "CUR/ICO: Invalid parameters");
                    return false;
                }

                Stream input(reinterpret_cast<const uint8_t *>(in_data), in_dataSize);

                Header header(input);
                if (!header.IsValid()) {
                    TraceLog(LOG_WARNING, "CUR/ICO: Not an ICO/CUR file");
                    return false;
                }

                TraceLog(LOG_INFO, "CUR/ICO: type = %u, count = %u", static_cast<unsigned>(header.type), header.count);

                std::vector<DirectoryEntry> directory(header.count);

                // Read and probe the entire directory for the best image
                for (size_t i = 0; i < header.count; i++) {
                    directory[i].ReadFromStream(input); // load the directory entry

                    TraceLog(LOG_INFO, "CUR/ICO: entry width = %u, height = %u, colorCount = %u, bytesInRes = %u, imageOffset = %u", directory[i].width,
                             directory[i].height, directory[i].colorCount, directory[i].bytesInRes, directory[i].imageOffset);
                }

                size_t imageIndex = 0; // use the first image in the directory by default
                bool foundBestImage = false;

                // Find the best image (32bpp or 24bpp)
                for (size_t i = 0; i < header.count; i++) {
                    // Simply pick one with the largest byte size
                    // Note that this can goof up if the file has mixed 32bpp RGB and PNG images. Not sure why anyone would create such a monstrosity
                    if (directory[i].width == 0 && directory[i].height == 0 && directory[i].colorCount == 0 &&
                        directory[i].bytesInRes >= directory[imageIndex].bytesInRes) {
                        TraceLog(LOG_INFO, "CUR/ICO: Attempt 1: entry %zu is better than %zu", i, imageIndex);
                        foundBestImage = true; // set the flag to true if we find the best image
                        imageIndex = i;        // save the index and keep looking
                    }
                }

                if (!foundBestImage) {
                    // Try again, but this time just check the color count
                    for (size_t i = 0; i < header.count; i++) {
                        if (directory[i].colorCount == 0 && directory[i].bytesInRes >= directory[imageIndex].bytesInRes) {
                            TraceLog(LOG_INFO, "CUR/ICO: Attempt 2: entry %zu is better than %zu", i, imageIndex);
                            foundBestImage = true; // set the flag to true if we find the best image
                            imageIndex = i;        // save the index and keep looking
                        }
                    }

                    if (!foundBestImage) {
                        // If we still did not find anything then we are probably dealing with a legacy file format. Simply pick one with the largest byte size
                        TraceLog(LOG_INFO, "CUR/ICO: Selecting image with largest bytesInRes");
                        for (size_t i = 0; i < header.count; i++) {
                            if (directory[i].bytesInRes >= directory[imageIndex].bytesInRes) {
                                TraceLog(LOG_INFO, "CUR/ICO: Attempt 3: entry %zu is better than %zu", i, imageIndex);
                                foundBestImage = true; // set the flag to true if we find the best image
                                imageIndex = i;        // save the index and keep looking
                            }
                        }
                    }
                }

                TraceLog(
                    LOG_INFO,
                    "CUR/ICO: Selected index = %zu, width = %u, height = %u, colorCount = %u, planes_xHotspot = %u, bitCount_yHotspot = %u, bytesInRes = %u, "
                    "imageOffset = %u",
                    imageIndex, directory[imageIndex].width, directory[imageIndex].height, directory[imageIndex].colorCount,
                    directory[imageIndex].planes_xHotspot, directory[imageIndex].bitCount_yHotspot, directory[imageIndex].bytesInRes,
                    directory[imageIndex].imageOffset);

                // Seek the location of the image data
                input.Seek(directory[imageIndex].imageOffset);

                // At this point the image can be a PNG or a Windows DIB
                // We'll use Renderer's memory loader if we detect that it's a PNG else we'll fallback to our Windows DIB code
                auto imgSig = input.Read<uint32_t>();
                if (imgSig == 0x474e5089u) {
                    // We have a PNG
                    input.Seek(directory[imageIndex].imageOffset); // seek to the start of the image data

                    TraceLog(LOG_INFO, "CUR/ICO: Loading PNG image");

                    const auto *pngData = reinterpret_cast<const unsigned char *>(input.GetData());
                    const int pngSize = static_cast<int>(input.GetSize() - input.GetPosition());

                    int pngWidth = 0;
                    int pngHeight = 0;
                    int pngChannels = 0;
                    unsigned char *pngPixels = stbi_load_from_memory(pngData, pngSize, &pngWidth, &pngHeight, &pngChannels, 4);
                    if (pngPixels == nullptr) {
                        TraceLog(LOG_WARNING, "CUR/ICO: Failed to load PNG payload");
                        return false;
                    }

                    Image png{};
                    png.data = pngPixels;
                    png.width = pngWidth;
                    png.height = pngHeight;
                    png.mipmaps = 1;
                    png.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                    png.owner = std::shared_ptr<void>(pngPixels, stbi_image_free);
                    ImageSwapRedBlue(png);

                    outImage = png;
                    return true;
                } else if (imgSig == BmpInfoHeader::GetStructSize()) {
                    // We have a Windows DIB
                    input.Seek(directory[imageIndex].imageOffset); // seek to the start of the image data

                    TraceLog(LOG_INFO, "CUR/ICO: Loading Windows DIB image");

                    // Read the DIB header
                    BmpInfoHeader bmpInfoHeader;
                    bmpInfoHeader.ReadFromStream(input);

                    TraceLog(LOG_INFO, "CUR/ICO: DIB width = %d, height = %d, bitCount = %u, planes = %u, compression = %u, sizeImage = %u",
                             bmpInfoHeader.width, bmpInfoHeader.height, bmpInfoHeader.bitCount, bmpInfoHeader.planes, bmpInfoHeader.compression,
                             bmpInfoHeader.sizeImage);

                    const auto width = static_cast<int>(std::abs(bmpInfoHeader.width));
                    const auto height = static_cast<int>(std::abs(bmpInfoHeader.height) >> 1); // height is always multiplied by 2 due to the mask
                    const auto colors = 1llu << bmpInfoHeader.bitCount;                        // get the total number of colors in the image
                    const auto stride = CalculateStride(width, bmpInfoHeader.bitCount);        // calculate the stride

                    TraceLog(LOG_INFO, "CUR/ICO: DIB stride = %d, colors = %llu", stride, colors);

                    // Sanity check
                    if (width <= 0 || height <= 0 || !colors) {
                        TraceLog(LOG_WARNING, "CUR/ICO: Invalid image properties");
                        return false;
                    }

                    // Allocate memory for the image
                    Image imageBuffer = CreateImage(width, height, ColorTransparent);
                    if (imageBuffer.data == nullptr) {
                        TraceLog(LOG_WARNING, "CUR/ICO: Failed to allocate image buffer");
                        return false;
                    }

                    auto *outData = static_cast<uint32_t *>(imageBuffer.data);

                    // Read the pixel data
                    switch (colors) {
                    case (1llu << 1): {
                        // This is a 1bpp (monochrome) image

                        Palette palette(input, static_cast<size_t>(colors));
                        TraceLog(LOG_INFO, "CUR/ICO: Read %zu colors from palette", palette.GetSize());

                        // Read the image
                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                *dst = palette.GetColor(((src[x >> 3] >> (7 - (x & 7))) & 1)).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 4): {
                        // This is a 4bpp (16-color) image

                        Palette palette(input, static_cast<size_t>(colors));
                        TraceLog(LOG_INFO, "CUR/ICO: Read %zu colors from palette", palette.GetSize());

                        // Read the image
                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                *dst = palette.GetColor((src[x >> 1] >> ((!(x & 1)) << 2)) & 0xF).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 8): {
                        // This is an 8bpp (256-color) image

                        Palette palette(input, static_cast<size_t>(colors));
                        TraceLog(LOG_INFO, "CUR/ICO: Read %zu colors from palette", palette.GetSize());

                        // Read the image
                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                *dst = palette.GetColor(src[x]).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 15): {
                        // This is a 15bpp (555 format) image

                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                auto index = x << 1;
                                auto pixel = src[index] | (src[index + 1] << 8);
                                auto r = static_cast<uint8_t>(Scale5To8((pixel >> 10) & 0x1f));
                                auto g = static_cast<uint8_t>(Scale5To8((pixel >> 5) & 0x1f));
                                auto b = static_cast<uint8_t>(Scale5To8(pixel & 0x1f));
                                *dst = Color(b, g, r, 255).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 16): {
                        // This is a 16bpp (565 format) image

                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                auto index = x << 1;
                                auto pixel = src[index] | (src[index + 1] << 8);
                                auto r = static_cast<uint8_t>(Scale5To8((pixel >> 11) & 0x1f));
                                auto g = static_cast<uint8_t>(Scale6To8((pixel >> 5) & 0x3f));
                                auto b = static_cast<uint8_t>(Scale5To8(pixel & 0x1f));
                                *dst = Color(b, g, r, 255).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 24): {
                        // This is a 24bpp (888 format) image

                        auto src = input.GetData();
                        auto dst = outData;

                        for (auto y = 0; y < height; y++) {
                            for (auto x = 0; x < width; x++) {
                                auto index = x * 3;
                                *dst = Color(src[index], src[index + 1], src[index + 2], 255).value;
                                ++dst;
                            }
                            src += stride;
                        }

                        // Read and apply the mask
                        MaskToAlpha(src, outData, width, height);
                    } break;

                    case (1llu << 32): {
                        // This is a 32bpp (8888 format) image
                        // No stride and no mask is needed

                        auto src = input.GetData();
                        auto dst = outData;
                        size_t pixels = static_cast<size_t>(width) * height;

                        for (size_t i = 0; i < pixels; i++) {
                            const uint8_t b = *src++;
                            const uint8_t g = *src++;
                            const uint8_t r = *src++;
                            const uint8_t a = *src++;
                            *dst = Color(b, g, r, a).value;
                            ++dst;
                        }
                    } break;

                    default:
                        // Unknown pixel format
                        TraceLog(LOG_WARNING, "CUR/ICO: Unknown pixel format: %u", bmpInfoHeader.bitCount);
                        return false;
                    }

                    // Flip the image
                    FlipVertically(outData, width, height);

                    outImage = imageBuffer;
                    outImage.width = width;
                    outImage.height = height;
                    outImage.mipmaps = 1;
                    outImage.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

                    return true;
                } else {
                    // Unknown image format
                    TraceLog(LOG_WARNING, "CUR/ICO: Unknown image format: 0x%08x", imgSig);
                    return false;
                }
            }
        };

    } // namespace

    Image LoadCurIcoImage(const uint8_t *data, int32_t dataSize) {
        Image img{};

        try {
            CurIcoImage curico;
            if (!curico.LoadFromMemory(data, static_cast<size_t>(dataSize), img)) {
                return img;
            }
        } catch (const std::exception &e) {
            TraceLog(LOG_WARNING, "CUR/ICO: Failed to load image: %s", e.what());
            FreeImageData(img);
        }

        return img;
    }

} // namespace QBX

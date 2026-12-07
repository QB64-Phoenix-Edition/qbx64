// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

//-----------------------------------------------------------------------------------------------------
// PCX image loader for QBX64
//
// Adapted from the QB64-PE PCX loader by a740g (og/qb64pe/internal/c/parts/video/image/sg_pcx).
// Rewritten to return a Renderer Image using the C standard library memory allocators.
//-----------------------------------------------------------------------------------------------------

#include "qbx_color.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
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

        class PCXImage {
            // Stream reader for files loaded into memory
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
            };

            ////////////////////////////////////////////////////////////
            // PCX File Structure
            //
            //    Header        128 bytes
            //
            //    Pixel Data    scan0 plane0
            //                  scan0 plane1
            //                  ..
            //                  scan0 planeN
            //                  scan1 plane0
            //                  scan1 plane1
            //                  ..
            //                  scan1 planeN
            //                  ...
            //                  scanM planeN
            //
            //    Palette       0x0C
            //    (8-bit only)  r0,g0,b0
            //                  r1,g1,b1
            //                  ...
            //                  r256,g256,b256
            ////////////////////////////////////////////////////////////

            enum Id : uint8_t { ZSoftPCX = 10 };

            enum Version : uint8_t { Version2_5 = 0, Version2_8_Palette = 2, Version2_8_DefaultPalette = 3, Version3_0 = 5 };

            enum Encoding : uint8_t { None = 0, RunLengthEncoded = 1 };

            enum PaletteType : uint8_t { Indexed = 1, Grayscale = 2 };

            static const auto RLEMask = 0xC0u;
            static const auto PaletteMarker = 0x0Cu;

            class Header {
              public:
                Id id = Id::ZSoftPCX;
                Version version = Version::Version3_0;
                Encoding encoding = Encoding::RunLengthEncoded;
                uint8_t bitsPerPixel;
                uint16_t xMin;
                uint16_t yMin;
                uint16_t xMax;
                uint16_t yMax;
                uint16_t hDpi;
                uint16_t vDpi;
                std::vector<uint8_t> colorMap;
                uint8_t reserved = 0;
                uint8_t nPlanes;
                uint16_t bytesPerLine;
                PaletteType paletteInfo;
                std::vector<uint8_t> filler;

              private:
                auto ReadByte(Stream &input) {
                    return input.Read<uint8_t>();
                }

                auto ReadUInt16(Stream &input) {
                    return input.Read<uint16_t>();
                }

              public:
                Header(Stream &input) : colorMap(48), filler(58) {
                    id = static_cast<Id>(ReadByte(input));
                    version = static_cast<Version>(ReadByte(input));
                    encoding = static_cast<Encoding>(ReadByte(input));
                    bitsPerPixel = ReadByte(input);
                    xMin = ReadUInt16(input);
                    yMin = ReadUInt16(input);
                    xMax = ReadUInt16(input);
                    yMax = ReadUInt16(input);
                    hDpi = ReadUInt16(input);
                    vDpi = ReadUInt16(input);
                    for (size_t i = 0; i < colorMap.size(); i++)
                        colorMap[i] = ReadByte(input);
                    reserved = ReadByte(input);
                    nPlanes = ReadByte(input);
                    bytesPerLine = ReadUInt16(input);
                    paletteInfo = static_cast<PaletteType>(ReadUInt16(input));
                    for (size_t i = 0; i < filler.size(); i++)
                        filler[i] = ReadByte(input);
                }

                Header() = delete;
            };

            // BGRA color class
            struct Color {
                uint32_t value;

                Color() : value(0) {}

                Color(uint32_t v) : value(v) {}

                Color(uint8_t b, uint8_t g, uint8_t r, uint8_t a = 0xFFu) : value(PackColor(r, g, b, a)) {}
            };

            // Manages the PCX image palette (dummy for 24bpp images)
            class Palette {
              public:
                [[maybe_unused]] static const uint8_t EGAColors = 16;

                enum class EGAPalette : uint8_t { MONO = 0, CGA = 1, EGA = 2 };

                static constexpr uint32_t MONO_PALETTE[] = {0x000000, 0xFFFFFF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000,
                                                            0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000};
                static constexpr uint32_t CGA_PALETTE[] = {0x000000, 0x00AAAA, 0xAA00AA, 0xAAAAAA, 0x000000, 0x000000, 0x000000, 0x000000,
                                                           0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000};
                static constexpr uint32_t EGA_PALETTE[] = {0x000000, 0x0000A8, 0x00A800, 0x00A8A8, 0xA80000, 0xA800A8, 0xA85400, 0xA8A8A8,
                                                           0x545454, 0x5454FE, 0x54FE54, 0x54FEFE, 0xFE5454, 0xFE54FE, 0xFEFE54, 0xFEFEFE};

              private:
                std::vector<Color> m_palette;

              public:
                Palette() {
                    LoadFromEGAPalette(EGAPalette::EGA);
                };

                Palette(size_t size) {
                    Resize(size);
                }

                Palette(EGAPalette type) {
                    LoadFromEGAPalette(type);
                }

                Palette(const std::vector<uint8_t> &colorMap) {
                    LoadFromColorMap(colorMap);
                }

                Palette(Stream &input, size_t size) {
                    LoadFromStream(input, size);
                }

                auto GetSize() {
                    return m_palette.size();
                }

                auto GetColor(size_t index) {
                    return m_palette[index];
                }

                void SetColor(size_t index, Color value) {
                    m_palette[index] = value;
                }

                void Resize(size_t size) {
                    if (size != 2 && size != 16 && size != 256)
                        throw std::runtime_error("Unsupported palette size: " + std::to_string(size));

                    m_palette.resize(size);
                }

                void LoadFromEGAPalette(EGAPalette type) {
                    const uint32_t *egaPalette;

                    switch (type) {
                    case EGAPalette::MONO:
                        egaPalette = MONO_PALETTE;
                        break;

                    case EGAPalette::CGA:
                        egaPalette = CGA_PALETTE;
                        break;

                    case EGAPalette::EGA:
                        egaPalette = EGA_PALETTE;
                        break;

                    default:
                        throw std::runtime_error("Unsupported EGAPalette type: " + std::to_string(static_cast<uint8_t>(type)));
                    }

                    m_palette.resize(16);

                    for (auto i = 0; i < 16; i++)
                        // egaPalette values are 0x00RRGGBB; construct BGRA directly
                        m_palette[i] = Color(static_cast<uint8_t>(egaPalette[i] & 0xffu), static_cast<uint8_t>((egaPalette[i] >> 8) & 0xffu),
                                             static_cast<uint8_t>((egaPalette[i] >> 16) & 0xffu), 255);
                }

                void LoadFromColorMap(const std::vector<uint8_t> &colorMap) {
                    if (colorMap.size() != 48)
                        throw std::runtime_error("Trying to read an unsupported palette size (" + std::to_string(colorMap.size()) + ") from a header ColorMap");

                    auto index = 0;
                    for (auto i = 0; i < 16; i++) {
                        const uint8_t red = colorMap[index++];
                        const uint8_t green = colorMap[index++];
                        const uint8_t blue = colorMap[index++];

                        m_palette[i] = Color(blue, green, red, 255);
                    }
                }

                void LoadFromStream(Stream &input, size_t size) {
                    if (size != 16 && size != 256)
                        throw std::runtime_error("Unsupported palette size: " + std::to_string(size));

                    m_palette.resize(size);

                    for (size_t i = 0; i < m_palette.size(); ++i) {
                        const uint8_t red = input.Read<uint8_t>();
                        const uint8_t green = input.Read<uint8_t>();
                        const uint8_t blue = input.Read<uint8_t>();

                        m_palette[i] = Color(blue, green, red, 255);
                    }
                }
            };

            // RLE decoder class
            class ByteReader {
                Stream &m_stream;
                bool isRLE;
                uint32_t m_count;
                uint8_t m_rleValue;

              public:
                ByteReader(Stream &stream, bool isRLE) : m_stream(stream), isRLE(isRLE), m_count(0), m_rleValue(0) {}

                uint8_t ReadByte() {
                    if (isRLE) {
                        if (m_count > 0) {
                            m_count--;
                            return m_rleValue;
                        }

                        auto code = m_stream.Read<uint8_t>();

                        if ((code & RLEMask) == RLEMask) {
                            m_count = static_cast<uint32_t>(code & (RLEMask ^ 0xff));
                            m_rleValue = m_stream.Read<uint8_t>();

                            m_count--;
                            return m_rleValue;
                        }

                        return code;
                    }

                    return m_stream.Read<uint8_t>();
                }

                void Reset() {
                    m_count = 0;
                    m_rleValue = 0;
                }

                ByteReader() = delete;
            };

            // Classes to handle reading indices of various bit depths from encoded streams
            class IndexReader {
                ByteReader &m_reader;
                uint32_t m_bitsPerPixel;
                uint32_t m_bitMask;
                uint32_t m_bitsRemaining = 0;
                uint32_t m_byteRead;

              public:
                IndexReader(ByteReader &reader, uint32_t bitsPerPixel) : m_reader(reader), m_bitsPerPixel(bitsPerPixel) {
                    if (!(bitsPerPixel == 1 || bitsPerPixel == 2 || bitsPerPixel == 4 || bitsPerPixel == 8))
                        throw std::runtime_error("bitsPerPixel must be 1, 2, 4 or 8. Got: " + std::to_string(bitsPerPixel));

                    m_bitMask = static_cast<uint32_t>((1 << static_cast<int>(m_bitsPerPixel)) - 1);
                }

                uint32_t ReadIndex() {
                    // NOTE: This does not work for non-power-of-two bits per pixel (e.g. 6) since it does not concatenate shift adjacent bytes together

                    if (m_bitsRemaining == 0) {
                        m_byteRead = m_reader.ReadByte();
                        m_bitsRemaining = 8;
                    }

                    // NOTE: Reads from the most significant bits
                    uint32_t index = (m_byteRead >> static_cast<int>(8 - m_bitsPerPixel)) & m_bitMask;
                    m_byteRead <<= static_cast<int>(m_bitsPerPixel);
                    m_bitsRemaining -= m_bitsPerPixel;

                    return index;
                }
            };

          public:
            PCXImage() = default;

            ~PCXImage() = default;

            bool LoadFromMemory(const void *in_data, size_t in_dataSize, Image &outImage) {
                if (!in_data || !in_dataSize) {
                    TraceLog(LOG_WARNING, "PCX: Invalid parameters");
                    return false;
                }

                // Prepare the memory input stream
                Stream input(reinterpret_cast<const uint8_t *>(in_data), in_dataSize);

                // Load and validate header
                Header header(input);

                if (header.id != Id::ZSoftPCX) {
                    TraceLog(LOG_WARNING, "PCX: Not a PCX file");
                    return false;
                }

                if (header.version != Version::Version3_0 && header.version != Version::Version2_8_Palette &&
                    header.version != Version::Version2_8_DefaultPalette && header.version != Version::Version2_5) {
                    TraceLog(LOG_WARNING, "PCX: Unsupported PCX version: %d", static_cast<int>(header.version));
                    return false;
                }

                if (header.bitsPerPixel != 1 && header.bitsPerPixel != 2 && header.bitsPerPixel != 4 && header.bitsPerPixel != 8) {
                    TraceLog(LOG_WARNING, "PCX: Unsupported PCX bits per pixel: %d", static_cast<int>(header.bitsPerPixel));
                    return false;
                }

                const int width = header.xMax - header.xMin + 1;
                const int height = header.yMax - header.yMin + 1;
                if (width < 0 || height < 0 || width > 0xffff || height > 0xffff) {
                    TraceLog(LOG_WARNING, "PCX: Invalid image dimensions: (%d, %d) - (%d, %d)", header.xMin, header.yMin, header.xMax, header.yMax);
                    return false;
                }

                // Pixels per line, including PCX's even-number-of-pixels buffer
                const int pixelsPerLine = header.bytesPerLine * 8 /*bitsPerByte*/ / header.bitsPerPixel;

                // Bits per pixel, including all bit planes
                const int bpp = header.bitsPerPixel * header.nPlanes;

                if (bpp != 1 && bpp != 2 && bpp != 4 && bpp != 8 && bpp != 24 && bpp != 32) {
                    TraceLog(LOG_WARNING, "PCX: Unsupported PCX bit depth: %d", bpp);
                    return false;
                }

                TraceLog(LOG_TRACE, "PCX: Loading: %i x %i pixels @ %i bpp, %i planes, %i bits / plane", width, height, bpp, static_cast<int>(header.nPlanes),
                         static_cast<int>(header.bitsPerPixel));

                // Load the palette
                Palette palette;

                if (bpp == 1) {
                    // PCX v3.0 1-bpp monochrome files frequently omit a usable 16-entry palette;
                    // use the standard EGA black/white 2-color palette consistently.
                    palette.LoadFromEGAPalette(Palette::EGAPalette::MONO);
                } else if (bpp < 8) {
                    // 16-color palette in the ColorMap portion of the header

                    switch (header.version) {
                    case Version::Version2_5:
                    case Version::Version2_8_DefaultPalette: {
                        switch (bpp) {
                        // 4-color CGA palette
                        case 2:
                            palette.LoadFromEGAPalette(Palette::EGAPalette::CGA);
                            break;

                        // 16-color EGA palette
                        default:
                        case 4:
                            palette.LoadFromEGAPalette(Palette::EGAPalette::EGA);
                            break;
                        }

                        break;
                    }

                    default:
                    case Version::Version2_8_Palette:
                    case Version::Version3_0: {
                        palette.LoadFromColorMap(header.colorMap);
                        break;
                    }
                    }
                } else if (bpp == 8) {
                    // 256-color palette is saved at the end of the file, with one byte marker

                    auto dataPosition = input.GetPosition();

                    input.Seek(input.GetSize() - (1 + (256 * 3)));

                    if (input.Read<uint8_t>() != PaletteMarker) {
                        TraceLog(LOG_WARNING, "PCX: Palette marker not present in file");
                        return false;
                    }

                    palette.LoadFromStream(input, 256);

                    input.Seek(dataPosition);
                } else {
                    // Dummy palette for 32-bit and 24-bit images

                    palette.Resize(256);
                }

                // Load the pixel data
                Image imageBuffer = CreateImage(width, height, ColorWhite);
                if (imageBuffer.data == nullptr) {
                    TraceLog(LOG_WARNING, "PCX: Failed to allocate image buffer");
                    return false;
                }

                // Accumulate indices across bit planes
                std::vector<uint32_t> indexBuffer(width);

                ByteReader byteReader(input, header.encoding == Encoding::RunLengthEncoded);
                std::unique_ptr<IndexReader> indexReader;

                auto *outData = static_cast<uint32_t *>(imageBuffer.data);

                for (int y = 0; y < height; y++) {
                    auto dstRow = &outData[y * width];
                    indexBuffer.assign(width, 0);

                    size_t offset = 0;

                    // Decode the RLE byte stream
                    byteReader.Reset();

                    // Read indices of a given length out of the byte stream
                    indexReader = std::make_unique<IndexReader>(byteReader, header.bitsPerPixel);

                    // Planes are stored consecutively for each scan line
                    for (int plane = 0; plane < header.nPlanes; plane++) {
                        for (int x = 0; x < pixelsPerLine; x++) {
                            auto index = indexReader->ReadIndex();

                            // Account for padding bytes
                            if (x < width) {
                                indexBuffer[x] |= (index << (plane * header.bitsPerPixel));
                            }
                        }
                    }

                    for (int x = 0; x < width; x++) {
                        uint32_t index = indexBuffer[x];

                        switch (bpp) {
                        case 32:
                            // PCX 32-bit planes are stored R, G, B, A.
                            dstRow[offset] = Color(ColorRed(index), ColorGreen(index), ColorBlue(index), ColorAlpha(index)).value;
                            break;

                        case 24:
                            // PCX 24-bit planes are stored R, G, B (byte 0 = red, byte 1 = green, byte 2 = blue).
                            // The Color constructor takes (blue, green, red), so map accordingly.
                            // Build BGRA so that a little-endian uint32_t read gives 0xAARRGGBB.
                            dstRow[offset] = Color(ColorRed(index), ColorGreen(index), ColorBlue(index), 255).value;
                            break;

                        default:
                            dstRow[offset] = palette.GetColor(index).value;
                        }

                        ++offset;
                    }
                }

                outImage = imageBuffer;
                outImage.width = width;
                outImage.height = height;
                outImage.mipmaps = 1;
                outImage.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

                return true;
            }
        };

    } // namespace

    Image LoadPcxImage(const uint8_t *data, int32_t dataSize) {
        Image img{};

        try {
            PCXImage pcx;
            if (!pcx.LoadFromMemory(data, static_cast<size_t>(dataSize), img)) {
                return img;
            }
        } catch (const std::exception &e) {
            TraceLog(LOG_WARNING, "PCX: Failed to load image: %s", e.what());
            FreeImageData(img);
        }

        return img;
    }

} // namespace QBX

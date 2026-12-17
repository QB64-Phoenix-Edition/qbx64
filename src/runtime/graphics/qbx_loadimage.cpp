// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_color.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "string/qbx_string.hpp"

#include "graphics/nanosvg/nanosvg.h"
#include "graphics/nanosvg/nanosvgrast.h"
#include "graphics/stb/stb_image.h"
#include "graphics/tiny_webp/tiny_webp.h"

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace QBX {

    // Forward declarations for the custom image loaders implemented in
    // qbx_image_pcx.cpp and qbx_image_curico.cpp.
    Image LoadPcxImage(const uint8_t *data, int32_t dataSize);
    Image LoadCurIcoImage(const uint8_t *data, int32_t dataSize);

    namespace {

        bool IsWebpHeader(const uint8_t *data, std::size_t size) {
            return size > 12 && data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F' && data[8] == 'W' && data[9] == 'E' && data[10] == 'B' &&
                   data[11] == 'P';
        }

        bool IsSvgHeader(const uint8_t *data, std::size_t size) {
            std::size_t i = 0;
            while (i < size && (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r')) {
                ++i;
            }
            if (i + 5 <= size && std::memcmp(&data[i], "<?xml", 5) == 0) {
                return true;
            }
            if (i + 4 <= size && std::memcmp(&data[i], "<svg", 4) == 0) {
                return true;
            }
            return false;
        }

        Image LoadWebpImage(const uint8_t *data, int32_t dataSize) {
            int width = 0;
            int height = 0;
            unsigned char *pixels =
                twp_read_from_memory(const_cast<void *>(static_cast<const void *>(data)), static_cast<int>(dataSize), &width, &height, twp_FORMAT_RGBA, 0);
            if (pixels == nullptr) {
                return Image{};
            }

            Image img{};
            img.data = pixels;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            img.owner = std::shared_ptr<void>(pixels, std::free);
            ImageSwapRedBlue(img);
            return img;
        }

        Image LoadSvgImage(const char *filename) {
            NSVGimage *svg = nsvgParseFromFile(filename, "px", 96.0f);
            if (svg == nullptr) {
                return Image{};
            }

            const int width = static_cast<int>(svg->width);
            const int height = static_cast<int>(svg->height);
            if (width <= 0 || height <= 0) {
                nsvgDelete(svg);
                return Image{};
            }

            const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            auto pixels = std::make_shared<std::vector<uint8_t>>(pixelCount * 4);

            NSVGrasterizer *rast = nsvgCreateRasterizer();
            if (rast == nullptr) {
                nsvgDelete(svg);
                return Image{};
            }

            nsvgRasterize(rast, svg, 0.0f, 0.0f, 1.0f, pixels->data(), width, height, width * 4);
            nsvgDeleteRasterizer(rast);
            nsvgDelete(svg);

            Image img{};
            img.data = pixels->data();
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            img.owner = pixels;
            ImageSwapRedBlue(img);
            return img;
        }

        Image LoadSvgImageFromMemory(const uint8_t *data, std::size_t size) {
            std::string svgXml(reinterpret_cast<const char *>(data), size);
            NSVGimage *svg = nsvgParse(svgXml.data(), "px", 96.0f);
            if (svg == nullptr) {
                return Image{};
            }

            const int width = static_cast<int>(svg->width);
            const int height = static_cast<int>(svg->height);
            if (width <= 0 || height <= 0) {
                nsvgDelete(svg);
                return Image{};
            }

            const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            auto pixels = std::make_shared<std::vector<uint8_t>>(pixelCount * 4);

            NSVGrasterizer *rast = nsvgCreateRasterizer();
            if (rast == nullptr) {
                nsvgDelete(svg);
                return Image{};
            }

            nsvgRasterize(rast, svg, 0.0f, 0.0f, 1.0f, pixels->data(), width, height, width * 4);
            nsvgDeleteRasterizer(rast);
            nsvgDelete(svg);

            Image img{};
            img.data = pixels->data();
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            img.owner = pixels;
            ImageSwapRedBlue(img);
            return img;
        }

    } // namespace

    int64_t Graphics::LoadImage(const DString &filename, int32_t mode, const DString &requirements) {
        Image img{};

        std::string reqUpper;
        if (requirements.Length() > 0) {
            reqUpper.reserve(requirements.Length());
            for (int64_t i = 0; i < requirements.Length(); ++i) {
                reqUpper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(requirements.Data()[i]))));
            }
        }

        const bool isMemory = (reqUpper.find("MEMORY") != std::string::npos);
        if (reqUpper.find("HARDWARE") != std::string::npos && (mode == 32 || mode == 0)) {
            mode = 33;
        }

        if (isMemory) {
            const unsigned char *memData = reinterpret_cast<const unsigned char *>(filename.Data());
            const int memLen = static_cast<int>(filename.Length());
            if (memLen > 0 && memData != nullptr) {
                int width = 0;
                int height = 0;
                int channels = 0;
                unsigned char *data = stbi_load_from_memory(memData, memLen, &width, &height, &channels, 4);
                if (data != nullptr) {
                    img.data = data;
                    img.width = width;
                    img.height = height;
                    img.mipmaps = 1;
                    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                    img.owner = std::shared_ptr<void>(data, stbi_image_free);
                    ImageSwapRedBlue(img);
                } else if (IsSvgHeader(memData, static_cast<std::size_t>(memLen))) {
                    img = LoadSvgImageFromMemory(memData, static_cast<std::size_t>(memLen));
                } else if (IsWebpHeader(memData, static_cast<std::size_t>(memLen))) {
                    img = LoadWebpImage(memData, memLen);
                } else if (memLen >= 1 && memData[0] == 0x0A) {
                    img = LoadPcxImage(memData, memLen);
                } else if (memLen >= 4 && memData[0] == 0x00 && memData[1] == 0x00 && (memData[2] == 0x01 || memData[2] == 0x02)) {
                    img = LoadCurIcoImage(memData, memLen);
                }
            }
        } else {
            const char *filePath = filename.Data();
            if (filePath && filePath[0] != '\0') {
                int width = 0;
                int height = 0;
                int channels = 0;
                unsigned char *data = stbi_load(filePath, &width, &height, &channels, 4);
                if (data != nullptr) {
                    img.data = data;
                    img.width = width;
                    img.height = height;
                    img.mipmaps = 1;
                    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                    img.owner = std::shared_ptr<void>(data, stbi_image_free);
                    ImageSwapRedBlue(img);
                } else {
                    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
                    if (file) {
                        const auto end = file.tellg();
                        file.seekg(0, std::ios::beg);
                        const auto size = static_cast<std::size_t>(end - file.tellg());
                        std::vector<uint8_t> fileData(size);
                        if (size > 0 && file.read(reinterpret_cast<char *>(fileData.data()), static_cast<std::streamsize>(size))) {
                            const int32_t fileSize = static_cast<int32_t>(size);
                            if (IsSvgHeader(fileData.data(), fileData.size())) {
                                img = LoadSvgImage(filePath);
                            } else if (IsWebpHeader(fileData.data(), fileData.size())) {
                                img = LoadWebpImage(fileData.data(), fileSize);
                            } else if (fileSize >= 1 && fileData[0] == 0x0A) {
                                img = LoadPcxImage(fileData.data(), fileSize);
                            } else if (fileSize >= 4 && fileData[0] == 0x00 && fileData[1] == 0x00 && (fileData[2] == 0x01 || fileData[2] == 0x02)) {
                                img = LoadCurIcoImage(fileData.data(), fileSize);
                            }
                        }
                    }
                }
            }
        }

        if (img.data == nullptr) {
            return -1;
        }

        const int64_t imageMode = (mode == 0) ? 32 : static_cast<int64_t>(mode);
        return GraphicsContext::Instance().NewImageFromRenderer(img, imageMode);
    }

    int64_t Graphics::LoadImage(const char *filename, int32_t mode, const char *requirements) {
        return LoadImage(DString(filename ? filename : ""), mode, DString(requirements ? requirements : ""));
    }

} // namespace QBX

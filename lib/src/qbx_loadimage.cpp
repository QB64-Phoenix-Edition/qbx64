#include "qbx_color.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

#include "../external/raylib/include/raylib.h"
#include "graphics/nanosvg/nanosvg.h"
#include "graphics/nanosvg/nanosvgrast.h"
#include "graphics/stb/stb_image.h"
#include "graphics/tiny_webp/tiny_webp.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

namespace QBX {

    // Forward declarations for the custom image loaders implemented in
    // qbx_image_pcx.cpp and qbx_image_curico.cpp.
    Image LoadPcxImage(const uint8_t *data, int32_t dataSize);
    Image LoadCurIcoImage(const uint8_t *data, int32_t dataSize);

    namespace {

        bool IsWebpHeader(const std::vector<uint8_t> &data) {
            return data.size() > 12 &&
                   data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F' &&
                   data[8] == 'W' && data[9] == 'E' && data[10] == 'B' && data[11] == 'P';
        }

        bool IsSvgHeader(const std::vector<uint8_t> &data) {
            std::size_t i = 0;
            while (i < data.size() && (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r')) {
                ++i;
            }
            if (i + 5 <= data.size() && std::memcmp(&data[i], "<?xml", 5) == 0) {
                return true;
            }
            if (i + 4 <= data.size() && std::memcmp(&data[i], "<svg", 4) == 0) {
                return true;
            }
            return false;
        }

        Image LoadWebpImage(const uint8_t *data, int32_t dataSize) {
            int width = 0;
            int height = 0;
            unsigned char *pixels = twp_read_from_memory(const_cast<void *>(static_cast<const void *>(data)),
                                                         static_cast<int>(dataSize),
                                                         &width,
                                                         &height,
                                                         twp_FORMAT_RGBA,
                                                         0);
            if (pixels == nullptr) {
                return Image{};
            }

            Image img{};
            img.data = pixels;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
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
            void *pixels = std::malloc(pixelCount * 4);
            if (pixels == nullptr) {
                nsvgDelete(svg);
                return Image{};
            }

            NSVGrasterizer *rast = nsvgCreateRasterizer();
            if (rast == nullptr) {
                std::free(pixels);
                nsvgDelete(svg);
                return Image{};
            }

            nsvgRasterize(rast, svg, 0.0f, 0.0f, 1.0f, static_cast<unsigned char *>(pixels), width, height, width * 4);
            nsvgDeleteRasterizer(rast);
            nsvgDelete(svg);

            Image img{};
            img.data = pixels;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            ImageSwapRedBlue(img);
            return img;
        }

    } // namespace

    int64_t Graphics::LoadImage(const char *filename, int32_t mode) {
        Image img{};

        // Try stb_image first for common image formats. stb_image returns
        // RGBA pixels (8 bits per channel); QBX stores 32-bit colors as BGRA
        // bytes, so the red and blue channels are swapped after loading.
        int width = 0;
        int height = 0;
        int channels = 0;
        unsigned char *data = stbi_load(filename, &width, &height, &channels, 4);
        if (data != nullptr) {
            img.data = data;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            ImageSwapRedBlue(img);
        } else {
            // stb_image could not load the file. Try loading it into memory
            // and dispatch to format-specific loaders based on the file header.
            std::ifstream file(filename, std::ios::binary | std::ios::ate);
            if (file) {
                const auto end = file.tellg();
                file.seekg(0, std::ios::beg);
                const auto size = static_cast<std::size_t>(end - file.tellg());
                std::vector<uint8_t> fileData(size);
                if (size > 0 && file.read(reinterpret_cast<char *>(fileData.data()), static_cast<std::streamsize>(size))) {
                    const int32_t fileSize = static_cast<int32_t>(size);
                    if (IsSvgHeader(fileData)) {
                        img = LoadSvgImage(filename);
                    } else if (IsWebpHeader(fileData)) {
                        img = LoadWebpImage(fileData.data(), fileSize);
                    } else if (fileSize >= 1 && fileData[0] == 0x0A) {
                        img = LoadPcxImage(fileData.data(), fileSize);
                    } else if (fileSize >= 4 && fileData[0] == 0x00 && fileData[1] == 0x00 &&
                               (fileData[2] == 0x01 || fileData[2] == 0x02)) {
                        img = LoadCurIcoImage(fileData.data(), fileSize);
                    }
                }
            }
        }

        if (img.data == nullptr) {
            return 0;
        }

        const int64_t imageMode = (mode == 0) ? 32 : static_cast<int64_t>(mode);
        return GraphicsContext::Instance().NewImageFromRaylib(img, imageMode);
    }

} // namespace QBX

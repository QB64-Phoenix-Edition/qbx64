#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstring>

namespace QBX {

    // Forward declarations for the custom image loaders implemented in
    // qbx_image_pcx.cpp and qbx_image_curico.cpp.
    Image LoadPcxImage(const uint8_t *data, int32_t dataSize);
    Image LoadCurIcoImage(const uint8_t *data, int32_t dataSize);

    int64_t Graphics::LoadImage(const char *filename, int32_t mode) {
        Image img{};
        bool needsChannelSwap = false;

        // Try Raylib first for common image formats. Suppress its warnings
        // while probing; we will emit our own warning if no loader succeeds.
        SetTraceLogLevel(LOG_ERROR);
        img = ::LoadImage(filename);
        SetTraceLogLevel(LOG_WARNING);

        if (img.data != nullptr) {
            needsChannelSwap = true;
        } else {
            // Raylib could not load the file. Try loading it into memory and
            // dispatch to the PCX or ICO/CUR loaders based on the file header.
            int fileSize = 0;
            unsigned char *fileData = ::LoadFileData(filename, &fileSize);

            if (fileData != nullptr && fileSize > 0) {
                if (fileSize >= 1 && fileData[0] == 0x0A) {
                    img = LoadPcxImage(fileData, fileSize);
                } else if (fileSize >= 4 && fileData[0] == 0x00 && fileData[1] == 0x00 &&
                           (fileData[2] == 0x01 || fileData[2] == 0x02)) {
                    img = LoadCurIcoImage(fileData, fileSize);
                }

                ::UnloadFileData(fileData);
            }
        }

        if (img.data == nullptr) {
            TraceLog(LOG_WARNING, "IMAGE: Failed to load %s", filename);
            return 0;
        }

        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            needsChannelSwap = true;
        }

        // The QBX64 CPU image shadow stores pixels so that a little-endian uint32_t
        // read gives 0xAARRGGBB, i.e. BGRA bytes. Raylib loaders return RGBA, so
        // swap red and blue. The custom loaders already produce BGRA.
        if (needsChannelSwap) {
            uint8_t *p = static_cast<uint8_t *>(img.data);
            for (int i = 0; i < img.width * img.height; ++i) {
                std::swap(p[0], p[2]);
                p += 4;
            }
        }

        const int64_t imageMode = (mode == 0) ? 32 : static_cast<int64_t>(mode);
        return GraphicsContext::Instance().NewImageFromRaylib(img, imageMode);
    }

} // namespace QBX

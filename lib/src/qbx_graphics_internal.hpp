#pragma once

#include "../raylib/include/raylib.h"

#include <vector>

namespace QBC {

    Color GetTextColor(uint32_t attr);

    inline Color GetQbcColor(uint32_t color) {
        // QB64 32-bit colors are 0xAARRGGBB.  Store them as BGRA in memory so a
        // little-endian uint32 read gives 0xAARRGGBB, matching _RED32/_GREEN32/
        // _BLUE32/_ALPHA32.  Color attributes 0-15 are mapped to the default QB
        // palette first, then packed into a Color the same way.
        uint32_t argb = color;
        if (color < 16) {
            static constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            argb = palette[color];
        }
        return Color{
            static_cast<unsigned char>(argb & 0xFF),         // blue  -> R channel byte
            static_cast<unsigned char>((argb >> 8) & 0xFF),  // green -> G channel byte
            static_cast<unsigned char>((argb >> 16) & 0xFF), // red   -> B channel byte
            static_cast<unsigned char>((argb >> 24) & 0xFF), // alpha -> A channel byte
        };
    }

    namespace GraphicsInternal {

        extern std::vector<Image> g_images;
        extern std::vector<int32_t> g_imageModes;
        extern std::vector<Texture2D> g_textures;

        // Returns the CPU image for a handle, creating a default 640x480 black
        // image at index 0 if the image store is empty.
        inline Image &GetImage(int32_t handle) {
            if (g_images.empty()) {
                g_images.push_back(GenImageColor(640, 480, BLACK));
                g_imageModes.push_back(32);
                g_textures.emplace_back();
            }
            if (handle < 0 || handle >= static_cast<int32_t>(g_images.size())) {
                return g_images[0];
            }
            return g_images[handle];
        }

        // Returns the GPU texture for a handle, creating it from the CPU image
        // on demand. Must be called on the main thread.
        Texture2D &GetTexture(int32_t handle);

        inline int32_t GetMode(int32_t handle) {
            if (g_imageModes.empty()) {
                return 32;
            }
            if (handle < 0 || handle >= static_cast<int32_t>(g_imageModes.size())) {
                return g_imageModes[0];
            }
            return g_imageModes[handle];
        }

        inline void SetMode(int32_t handle, int32_t mode) {
            GetImage(handle); // ensure parallel storage exists
            g_imageModes[static_cast<std::size_t>(handle)] = mode;
        }

        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        const Font &GetFont(int32_t fontHeight);

    } // namespace GraphicsInternal

} // namespace QBC

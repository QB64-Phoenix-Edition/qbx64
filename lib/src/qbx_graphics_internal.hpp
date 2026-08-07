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
        extern std::vector<int64_t> g_imageModes;
        extern std::vector<Texture2D> g_textures;
        extern std::vector<std::size_t> g_freeImageIndices;

        // QB64-PE image handles are negative values starting at -11 for the first
        // image and decrementing by one for each new image.  Handle 0 is the screen
        // and -10 is the console pseudo-handle; both resolve to index 0.  Positive
        // values are accepted as raw indices for backward compatibility.
        inline std::size_t ImageHandleToIndex(int64_t handle) {
            if (handle == 0) {
                return 0;
            }
            if (handle <= -10) {
                const int64_t idx = -handle - 10;
                if (idx >= 0 && idx < static_cast<int64_t>(g_images.size())) {
                    return static_cast<std::size_t>(idx);
                }
                return 0;
            }
            if (handle > 0 && handle < static_cast<int64_t>(g_images.size())) {
                return static_cast<std::size_t>(handle);
            }
            return 0;
        }

        inline int64_t ImageHandleFromIndex(std::size_t index) {
            if (index == 0) {
                return 0;
            }
            return -(static_cast<int64_t>(index) + 10);
        }

        inline bool IsImageHandleValid(int64_t handle) {
            const std::size_t index = ImageHandleToIndex(handle);
            return index < g_images.size() && g_images[index].data != nullptr;
        }

        // Reuse a freed image slot or append a new one, returning its vector index.
        inline std::size_t AcquireImageSlot() {
            if (g_images.empty()) {
                g_images.push_back(GenImageColor(640, 480, BLACK));
                g_imageModes.push_back(32);
                g_textures.emplace_back();
            }
            if (!g_freeImageIndices.empty()) {
                const std::size_t index = g_freeImageIndices.back();
                g_freeImageIndices.pop_back();
                return index;
            }
            g_images.emplace_back();
            g_imageModes.emplace_back();
            g_textures.emplace_back();
            return g_images.size() - 1;
        }

        // Mark an image slot as unused so it can be reused.
        inline void ReleaseImageSlot(std::size_t index) {
            if (index < g_images.size()) {
                g_images[index] = Image{};
                g_imageModes[index] = -1; // freed/invalid sentinel
                g_textures[index] = Texture2D{};
                g_freeImageIndices.push_back(index);
            }
        }

        // Returns the CPU image for a handle, creating a default 640x480 black
        // image at index 0 if the image store is empty.
        inline Image &GetImage(int64_t handle) {
            if (g_images.empty()) {
                g_images.push_back(GenImageColor(640, 480, BLACK));
                g_imageModes.push_back(32);
                g_textures.emplace_back();
            }
            const std::size_t index = ImageHandleToIndex(handle);
            if (index < g_images.size() && g_images[index].data != nullptr) {
                return g_images[index];
            }
            return g_images[0];
        }

        // Returns the GPU texture for a handle, creating it from the CPU image
        // on demand. Must be called on the main thread.
        Texture2D &GetTexture(int64_t handle);

        inline int64_t GetMode(int64_t handle) {
            if (g_imageModes.empty()) {
                return 32;
            }
            const std::size_t index = ImageHandleToIndex(handle);
            if (index < g_imageModes.size()) {
                return g_imageModes[index];
            }
            return g_imageModes[0];
        }

        inline void SetMode(int64_t handle, int64_t mode) {
            GetImage(handle); // ensure parallel storage exists
            const std::size_t index = ImageHandleToIndex(handle);
            g_imageModes[index] = static_cast<int64_t>(mode);
        }

        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        const Font &GetFont(int64_t fontHeight);

    } // namespace GraphicsInternal

} // namespace QBC

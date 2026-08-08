#pragma once

#include "qbx_graphics_context.hpp"

#include <vector>

namespace QBX {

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

        // Reference aliases into the GraphicsContext singleton storage.  These are
        // kept so existing per-method graphics .cpp files that access the vectors
        // directly continue to compile while the real state lives in the
        // GraphicsContext singleton.
        extern std::vector<Image> &g_images;
        extern std::vector<int64_t> &g_imageModes;
        extern std::vector<Texture2D> &g_textures;
        extern std::vector<std::size_t> &g_freeImageIndices;
        extern std::vector<uint8_t> &g_imageConsole;

        // QB64-PE image handles: 0 is screen page 0, positive values are screen
        // page numbers, and negative values are user image indices (-index).
        inline std::size_t ImageHandleToIndex(int64_t handle) {
            return GraphicsContext::Instance().ImageHandleToIndex(handle);
        }

        inline int64_t ImageHandleFromIndex(std::size_t index) {
            return GraphicsContext::Instance().ImageHandleFromIndex(index);
        }

        inline bool IsImageHandleValid(int64_t handle) {
            return GraphicsContext::Instance().IsImageHandleValid(handle);
        }

        inline bool IsConsoleImage(int64_t handle) {
            return GraphicsContext::Instance().IsConsoleImage(handle);
        }

        // Reuse a freed image slot or append a new one, returning its vector index.
        inline std::size_t AcquireImageSlot() {
            return GraphicsContext::Instance().AcquireImageSlot();
        }

        // Mark an image slot as unused so it can be reused.
        inline void ReleaseImageSlot(std::size_t index) {
            GraphicsContext::Instance().ReleaseImageSlot(index);
        }

        // Returns the CPU image for a handle, creating a default 640x480 black
        // image at index 0 if the image store is empty.
        inline Image &GetImage(int64_t handle) {
            return GraphicsContext::Instance().GetImage(handle);
        }

        // Returns the GPU texture for a handle, creating it from the CPU image
        // on demand. Must be called on the main thread.
        inline Texture2D &GetTexture(int64_t handle) {
            return GraphicsContext::Instance().GetTexture(handle);
        }

        inline int64_t GetMode(int64_t handle) {
            return GraphicsContext::Instance().GetMode(handle);
        }

        inline void SetMode(int64_t handle, int64_t mode) {
            GraphicsContext::Instance().SetMode(handle, mode);
        }

        // Font helpers are defined in qbx_textmode.cpp for the legacy
        // per-method rendering path.
        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        const ::Font &GetFont(int64_t fontHeight);

    } // namespace GraphicsInternal

} // namespace QBX

#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    // Static class-member definitions.
    bool Graphics::m_active = false;
    int32_t Graphics::m_destHandle = 0;
    int32_t Graphics::m_sourceHandle = 0;

    namespace GraphicsInternal {

        std::vector<Image> g_images;
        std::vector<int32_t> g_imageModes;
        std::vector<Texture2D> g_textures;
        RenderTexture2D g_screenTarget{};

    } // namespace GraphicsInternal

    void Graphics::Init() {
        if (m_active)
            return;
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(640, 480, "QBX64");
        SetTargetFPS(60);
        GraphicsInternal::g_screenTarget = LoadRenderTexture(640, 480);

        BeginTextureMode(GraphicsInternal::g_screenTarget);
        ClearBackground(BLACK);
        EndTextureMode();

        m_active = true;
        m_destHandle = 0;
        m_sourceHandle = 0;
    }

    void Graphics::Cleanup() {
        if (!m_active)
            return;
        UnloadRenderTexture(GraphicsInternal::g_screenTarget);
        for (Image &img : GraphicsInternal::g_images) {
            if (img.data != nullptr) {
                UnloadImage(img);
            }
        }
        GraphicsInternal::g_images.clear();
        GraphicsInternal::g_imageModes.clear();
        CloseWindow();
        m_active = false;
    }

    bool Graphics::IsActive() {
        return m_active;
    }

} // namespace QBC

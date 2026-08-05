#pragma once

#include "../raylib/include/raylib.h"

#include <vector>

namespace QBC {

    namespace GraphicsInternal {

        extern std::vector<Image> g_images;
        extern std::vector<Texture2D> g_textures;
        extern RenderTexture2D g_screenTarget;

    } // namespace GraphicsInternal

} // namespace QBC

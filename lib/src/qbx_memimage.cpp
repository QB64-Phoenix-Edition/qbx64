#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_memory.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags) {
            (void)flags;
            Image &img = GraphicsInternal::GetImage(handle);
            if (img.data == nullptr || img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 || img.width <= 0 || img.height <= 0) {
                return {0, 0, 0, 0, 0, 0};
            }
            std::size_t size = static_cast<std::size_t>(img.width) * img.height * 4;
            void *ptr = std::malloc(size);
            if (ptr) {
                std::memcpy(ptr, img.data, size);
            }
            return {reinterpret_cast<intptr_t>(ptr), static_cast<int64_t>(size), 0, 4, static_cast<int32_t>(handle), 0};
        }

    } // namespace Memory
} // namespace QBX

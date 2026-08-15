#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_memory.hpp"

#include <cstdint>

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags) {
            (void)flags;
            Image &img = GraphicsInternal::GetImage(handle);
            if (img.data == nullptr || img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 || img.width <= 0 || img.height <= 0) {
                return {0, 0, 0, 0, 0, 0};
            }
            const std::size_t size = static_cast<std::size_t>(img.width) * img.height * 4;
            return {reinterpret_cast<intptr_t>(img.data), static_cast<int64_t>(size), 0, 4, handle, 0};
        }

    } // namespace Memory
} // namespace QBX

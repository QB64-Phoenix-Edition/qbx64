// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"
#include "memory/qbx_memory.hpp"

#include <cstdint>

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags) {
            (void)flags;
            if (handle == 0) {
                const GraphicsContext &gc = GraphicsContext::Instance();
                const int64_t writeHandle = gc.GetDest();
                if (writeHandle != 0 && gc.IsImageHandleValid(writeHandle)) {
                    handle = writeHandle;
                } else {
                    const int64_t readHandle = gc.GetSource();
                    if (readHandle != 0 && gc.IsImageHandleValid(readHandle)) {
                        handle = readHandle;
                    }
                }
            }
            const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(handle);
            if (state.mode == 0) {
                const std::size_t pitch = static_cast<std::size_t>(state.textCols) * sizeof(TextCell);
                const std::size_t size = pitch * static_cast<std::size_t>(state.textRows);
                return {reinterpret_cast<intptr_t>(state.textBuffer.data()), static_cast<int64_t>(size), 0, static_cast<int64_t>(sizeof(TextCell)), handle, 0,
                        static_cast<uint32_t>(MemBlockState::Active)};
            }
            Image &img = GraphicsInternal::GetImage(handle);
            if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
                return {};
            }
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const std::size_t size = static_cast<std::size_t>(img.width) * img.height;
                return {reinterpret_cast<intptr_t>(img.data), static_cast<int64_t>(size), 0, 1, handle, 0, static_cast<uint32_t>(MemBlockState::Active)};
            }
            if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                const std::size_t size = static_cast<std::size_t>(img.width) * img.height * 4;
                return {reinterpret_cast<intptr_t>(img.data), static_cast<int64_t>(size), 0, 4, handle, 0, static_cast<uint32_t>(MemBlockState::Active)};
            }
            return {};
        }

    } // namespace Memory
} // namespace QBX

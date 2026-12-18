// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

#include <algorithm>

namespace QBX {

    void Graphics::Cls(uint32_t color, int32_t method) {
        GraphicsContext::Instance().Cls(color, method);
    }

    int64_t GraphicsContext::GetTextRowCount(const ImageState &state) {
        if (state.mode == 0) {
            return std::max<int64_t>(1, state.textRows);
        }
        const int64_t fontHeight = std::max<int64_t>(1, FontHeight(state.fontHandle));
        return std::max<int64_t>(1, state.height / fontHeight);
    }

    void GraphicsContext::Cls(uint32_t color, int32_t method) {
        if (Error::IsPending()) {
            return;
        }
        if (method < static_cast<int32_t>(ClearMethod::EntirePage) || method > static_cast<int32_t>(ClearMethod::TextViewport)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        Cls(GetDest(), static_cast<ClearMethod>(method), color);
    }

    std::optional<int64_t> GraphicsContext::Cls(int64_t handle, ClearMethod method, std::optional<uint32_t> color) {
        if (Error::IsPending()) {
            return std::nullopt;
        }

        ImageState &state = GetImageState(handle);
        const bool text = state.mode == 0;
        const bool indexed = IsPalettedMode(state.mode);
        const uint32_t fill = color.value_or(text ? state.textBg : state.backgroundColor);
        if (color && (text || indexed) && fill >= state.palette.size()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return std::nullopt;
        }

        const int64_t firstTextRow = state.hasViewPrint ? state.viewPrintTop : 1;
        const bool fullPage = method == ClearMethod::EntirePage;
        const bool textViewport = method == ClearMethod::TextViewport;
        if (text) {
            if (method == ClearMethod::GraphicsViewport || state.textRows <= 0) {
                return std::nullopt;
            }

            std::lock_guard<std::mutex> lock(m_textMutex);
            const TextCell cell{' ', state.textFg, static_cast<uint8_t>(fill)};
            if (fullPage) {
                std::fill(state.textBuffer.begin(), state.textBuffer.end(), cell);
            } else {
                const int64_t lastTextRow = std::min(state.hasViewPrint ? state.viewPrintBottom : state.textRows, state.textRows - 1);
                if (lastTextRow >= firstTextRow) {
                    const auto start = static_cast<std::size_t>((firstTextRow - 1) * state.textCols);
                    const auto count = static_cast<std::size_t>((lastTextRow - firstTextRow + 1) * state.textCols);
                    std::fill_n(state.textBuffer.begin() + start, count, cell);
                }
                if (!textViewport) {
                    std::fill_n(state.textBuffer.end() - state.textCols, state.textCols, cell);
                }
            }
            state.cursorCol = 1;
            state.cursorRow = fullPage ? 1 : firstTextRow;
            state.textDirty = true;
            return std::nullopt;
        }

        Image &img = GetImage(handle);
        if (img.data == nullptr) {
            return std::nullopt;
        }

        int64_t left = 0;
        int64_t top = 0;
        int64_t right = img.width;
        int64_t bottom = img.height;
        if (textViewport) {
            const int64_t rows = GetTextRowCount(state);
            const int64_t lastTextRow = std::min(state.hasViewPrint ? state.viewPrintBottom : rows, rows - 1);
            const int64_t fontHeight = std::max<int64_t>(1, FontHeight(state.fontHandle));
            top = (firstTextRow - 1) * fontHeight;
            bottom = std::min<int64_t>(img.height, lastTextRow * fontHeight);
        } else if (!fullPage && state.hasView) {
            left = std::max<int64_t>(0, state.viewMinX);
            top = std::max<int64_t>(0, state.viewMinY);
            right = std::min(right, static_cast<int64_t>(state.viewMaxX) + 1);
            bottom = std::min(bottom, static_cast<int64_t>(state.viewMaxY) + 1);
        }

        if (left < right && top < bottom) {
            const auto fillRows = [&](auto pixel) {
                using Pixel = decltype(pixel);
                auto *pixels = static_cast<Pixel *>(img.data);
                const auto stride = static_cast<std::size_t>(img.width);
                const auto width = static_cast<std::size_t>(right - left);
                for (int64_t row = top; row < bottom; ++row) {
                    std::fill_n(pixels + static_cast<std::size_t>(row) * stride + left, width, pixel);
                }
            };
            if (indexed) {
                fillRows(static_cast<uint8_t>(fill));
            } else if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                // The packed AARRGGBB value is stored as BGRA bytes on supported targets.
                fillRows(fill);
                UploadImageToRenderTexture(handle);
            }
        }

        if (fullPage || textViewport || !state.hasView) {
            state.cursorCol = 1;
            state.cursorRow = textViewport ? firstTextRow : 1;
            return state.cursorRow;
        }
        return std::nullopt;
    }

} // namespace QBX

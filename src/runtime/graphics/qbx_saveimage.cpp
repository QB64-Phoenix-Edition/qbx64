// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "system/qbx_mainloop.hpp"
#include "stb/stb_image_write.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>
#include <vector>

namespace QBX {
    void Graphics::SaveImage(const DString &filename, int64_t imageHandle, const DString &requirements) {
        QBX::MainLoop::RunOnMainThread([filename, imageHandle, requirements] {
            int64_t handle = imageHandle;
            if (handle == -2147483648LL) {
                handle = GetDest();
            }
            if (!GraphicsInternal::IsImageHandleValid(handle) && handle != 0) {
                Error::Raise(Error::Code::InvalidHandle);
                return;
            }

            GraphicsContext &gc = GraphicsContext::Instance();
            Image rendered{};
            const Image *src = nullptr;
            if (gc.IsTextMode(handle)) {
                int32_t textW = 0;
                int32_t textH = 0;
                rendered = gc.RenderTextSurface(handle, textW, textH);
                if (rendered.data == nullptr || rendered.width <= 0 || rendered.height <= 0) {
                    if (rendered.data != nullptr) {
                        FreeImageData(rendered);
                    }
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
                src = &rendered;
            } else {
                Image &img = GraphicsInternal::GetImage(handle);
                if (!img.data || img.width <= 0 || img.height <= 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
                src = &img;
            }

            std::string ext(requirements);
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
            std::string path(filename);

            if (ext.empty()) {
                size_t dot = path.find_last_of('.');
                if (dot != std::string::npos) {
                    ext = path.substr(dot + 1);
                    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
                } else {
                    ext = "png"; // default
                }
            }

            if (ext == "jpeg")
                ext = "jpg";

            // Convert source pixels (BGRA, RGB, or indexed palette) to 32-bit RGBA for stb_image_write.
            const int32_t w = src->width;
            const int32_t h = src->height;
            const std::size_t pixelCount = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
            std::vector<uint8_t> rgba(pixelCount * 4);
            const uint8_t *pixels = static_cast<const uint8_t *>(src->data);

            if (src->format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const auto &palette = gc.GetImageState(handle).palette;
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    const uint8_t idx = pixels[i];
                    const uint32_t argb = (idx < palette.size()) ? palette[idx] : PackColor(idx, idx, idx);
                    rgba[i * 4 + 0] = static_cast<uint8_t>((argb >> 16) & 0xFFu); // R
                    rgba[i * 4 + 1] = static_cast<uint8_t>((argb >> 8) & 0xFFu);  // G
                    rgba[i * 4 + 2] = static_cast<uint8_t>(argb & 0xFFu);         // B
                    rgba[i * 4 + 3] = static_cast<uint8_t>((argb >> 24) & 0xFFu); // A
                }
            } else if (src->format == PIXELFORMAT_UNCOMPRESSED_R8G8B8) {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    rgba[i * 4 + 0] = pixels[i * 3 + 2];
                    rgba[i * 4 + 1] = pixels[i * 3 + 1];
                    rgba[i * 4 + 2] = pixels[i * 3 + 0];
                    rgba[i * 4 + 3] = 255;
                }
            } else {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    rgba[i * 4 + 0] = pixels[i * 4 + 2]; // R
                    rgba[i * 4 + 1] = pixels[i * 4 + 1]; // G
                    rgba[i * 4 + 2] = pixels[i * 4 + 0]; // B
                    rgba[i * 4 + 3] = pixels[i * 4 + 3]; // A
                }
            }

            if (rendered.data != nullptr) {
                FreeImageData(rendered);
            }

            int success = 0;
            if (ext == "png") {
                success = stbi_write_png(path.c_str(), w, h, 4, rgba.data(), w * 4);
            } else if (ext == "bmp") {
                success = stbi_write_bmp(path.c_str(), w, h, 4, rgba.data());
            } else if (ext == "jpg") {
                success = stbi_write_jpg(path.c_str(), w, h, 4, rgba.data(), 90);
            } else if (ext == "tga") {
                success = stbi_write_tga(path.c_str(), w, h, 4, rgba.data());
            } else {
                success = stbi_write_png(path.c_str(), w, h, 4, rgba.data(), w * 4);
            }
            if (success == 0) {
                Error::Raise(Error::Code::PathFileAccessError);
            }
        });
    }
} // namespace QBX

#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"
#include "stb/stb_image_write.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>
#include <vector>

namespace QBX {
    void Graphics::SaveImage(const DString &filename, int64_t imageHandle, const DString &requirements) {
        QBX::MainLoop::RunOnMainThread([filename, imageHandle, requirements] {
            std::ofstream log("saveimage.log", std::ios::app);
            log << "SaveImage called with filename=" << std::string_view(filename) << " handle=" << imageHandle << "\n";
            int64_t handle = imageHandle;
            if (handle == -2147483648LL) {
                handle = GetDest();
            }
            if (!GraphicsInternal::IsImageHandleValid(handle) && handle != 0) {
                log << "Invalid handle\n";
                Error::Raise(Error::Code::InvalidHandle);
                return;
            }

            Image &img = GraphicsInternal::GetImage(handle);
            if (!img.data || img.width <= 0 || img.height <= 0) {
                log << "Invalid image data: " << (img.data ? "has data" : "no data") << " " << img.width << "x" << img.height << "\n";
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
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

            log << "Writing " << path << " format " << ext << " size " << img.width << "x" << img.height << "\n";

            // Convert BGRA to RGBA
            std::vector<uint8_t> rgba(img.width * img.height * 4);
            const uint8_t *bgra = static_cast<const uint8_t *>(img.data);
            for (int i = 0; i < img.width * img.height; ++i) {
                rgba[i * 4 + 0] = bgra[i * 4 + 2]; // R
                rgba[i * 4 + 1] = bgra[i * 4 + 1]; // G
                rgba[i * 4 + 2] = bgra[i * 4 + 0]; // B
                rgba[i * 4 + 3] = bgra[i * 4 + 3]; // A
            }

            int success = 0;
            if (ext == "png") {
                success = stbi_write_png(path.c_str(), img.width, img.height, 4, rgba.data(), img.width * 4);
            } else if (ext == "bmp") {
                success = stbi_write_bmp(path.c_str(), img.width, img.height, 4, rgba.data());
            } else if (ext == "jpg") {
                success = stbi_write_jpg(path.c_str(), img.width, img.height, 4, rgba.data(), 90);
            } else if (ext == "tga") {
                success = stbi_write_tga(path.c_str(), img.width, img.height, 4, rgba.data());
            } else {
                success = stbi_write_png(path.c_str(), img.width, img.height, 4, rgba.data(), img.width * 4);
            }

            log << "Success=" << success << "\n";
        });
    }
} // namespace QBX

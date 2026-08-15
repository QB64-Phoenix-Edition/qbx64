#include "qbx_graphics_context.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_gl.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"
#include "window/qbx_window.hpp"
#include "graphics/qbx_renderer.hpp"

#include "fonts/vga8x16.hh"
#include "fonts/vga8x8.hh"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace QBX {

    namespace {

        RenderTexture2D ToRenderTexture2D(const Renderer::RenderTexture &rt) {
            RenderTexture2D out{};
            out.id = rt.id;
            out.texture.id = rt.texture;
            out.texture.width = rt.width;
            out.texture.height = rt.height;
            out.texture.mipmaps = 1;
            out.texture.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            return out;
        }

        bool GetModeDimensions(int32_t mode, int64_t &w, int64_t &h) {
            switch (mode) {
            case 0:
                w = 640;
                h = 400;
                return true;
            case 1:
            case 7:
            case 13:
                w = 320;
                h = 200;
                return true;
            case 2:
            case 8:
                w = 640;
                h = 200;
                return true;
            case 9:
            case 10:
                w = 640;
                h = 350;
                return true;
            case 11:
            case 12:
            case 32:
            case 256:
                w = 640;
                h = 480;
                return true;
            default:
                w = 640;
                h = 480;
                return false;
            }
        }

        int32_t GetModePageCount(int32_t mode) {
            (void)mode;
            return 1;
        }

        constexpr uint32_t DefaultColor16(int32_t index) {
            constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            return palette[index & 0x0F];
        }

        std::vector<uint32_t> BuildDefaultPalette(int32_t mode) {
            std::vector<uint32_t> palette;
            if (mode == 0) {
                palette.resize(16);
                for (int32_t i = 0; i < 16; ++i) {
                    palette[static_cast<std::size_t>(i)] = DefaultColor16(i);
                }
                return palette;
            }
            int32_t count = 0;
            switch (mode) {
            case 1:
            case 10:
                count = 4;
                break;
            case 2:
            case 11:
                count = 2;
                break;
            case 7:
            case 8:
            case 9:
            case 12:
                count = 16;
                break;
            case 13:
            case 256:
                count = 256;
                break;
            default:
                count = 16;
                break;
            }
            palette.resize(static_cast<std::size_t>(count));
            for (int32_t i = 0; i < count; ++i) {
                if (i < 16) {
                    palette[static_cast<std::size_t>(i)] = DefaultColor16(i);
                } else if (i < 232) {
                    // 6x6x6 color cube for the default 256-color palette.
                    const int32_t c = i - 16;
                    static constexpr uint8_t levels[6] = {0, 51, 102, 153, 204, 255};
                    const int32_t r = levels[(c / 36) % 6];
                    const int32_t g = levels[(c / 6) % 6];
                    const int32_t b = levels[c % 6];
                    palette[static_cast<std::size_t>(i)] = PackColor(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b));
                } else {
                    // 24-entry grayscale ramp.
                    const int32_t v = (i - 232) * 255 / 23;
                    const uint32_t u = static_cast<uint32_t>(v);
                    palette[static_cast<std::size_t>(i)] = PackColor(static_cast<uint8_t>(u), static_cast<uint8_t>(u), static_cast<uint8_t>(u));
                }
            }
            return palette;
        }

        void ScrollTextBuffer(std::vector<TextCell> &buffer, int64_t cols, int64_t rows, uint8_t fg, uint8_t bg) {
            for (int64_t row = 1; row < rows; ++row) {
                std::copy(buffer.begin() + row * cols, buffer.begin() + (row + 1) * cols, buffer.begin() + (row - 1) * cols);
            }
            std::fill(buffer.begin() + (rows - 1) * cols, buffer.end(), TextCell{' ', fg, bg});
        }

        constexpr uint32_t TextColorArgb(uint8_t index) {
            constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            return palette[index & 0x0F];
        }

        inline uint32_t PaletteEntryToU32(const std::vector<uint32_t> &palette, uint8_t index) {
            if (index < palette.size()) {
                return palette[index];
            }
            return PackColor(0, 0, 0);
        }

        inline void UpdateTextColors(GraphicsContext::ImageState &state) {
            const uint8_t fgIndex = static_cast<uint8_t>(state.textFg & 0x0F);
            const uint8_t bgIndex = static_cast<uint8_t>((state.textBg & 0x07) | (state.blinkEnabled ? 0 : ((state.textFg & 0x10) ? 8 : 0)));
            state.foregroundColor = PaletteEntryToU32(state.palette, fgIndex);
            state.backgroundColor = PaletteEntryToU32(state.palette, bgIndex);
        }

    } // namespace

    GraphicsContext &GraphicsContext::Instance() {
        static GraphicsContext s_instance;
        return s_instance;
    }

    void GraphicsContext::CreateBuiltinFont(BuiltinFont &bf, int32_t charHeight, const unsigned char *data) {
        constexpr int32_t gridCols = 16;
        constexpr int32_t gridRows = 16;
        constexpr int32_t charWidth = 8;
        const int32_t atlasW = gridCols * charWidth;
        const int32_t atlasH = gridRows * charHeight;

        Image atlas = CreateImage(atlasW, atlasH, ColorTransparent);
        for (int32_t ch = 0; ch < 256; ++ch) {
            const int32_t gridCol = ch % gridCols;
            const int32_t gridRow = ch / gridCols;
            for (int32_t row = 0; row < charHeight; ++row) {
                const uint8_t bits = static_cast<uint8_t>(data[ch * charHeight + row]);
                for (int32_t bit = 0; bit < charWidth; ++bit) {
                    if ((bits & (0x80 >> bit)) != 0) {
                        const int32_t x = gridCol * charWidth + bit;
                        const int32_t y = gridRow * charHeight + row;
                        DrawPixel(atlas, x, y, ColorToBgra(ColorWhite), false);
                    }
                }
            }
        }

        bf.glyphStorage = std::make_unique<GlyphInfo[]>(256);
        bf.recStorage = std::make_unique<Rectangle[]>(256);
        ::Font &font = bf.font;
        font.baseSize = charHeight;
        font.glyphCount = 256;
        font.glyphPadding = 0;
        font.texture.id = Renderer::LoadTextureFromImage(ToRaylibImage(atlas));
        font.texture.width = atlas.width;
        font.texture.height = atlas.height;
        font.texture.mipmaps = 1;
        font.texture.format = atlas.format;
        FreeImageData(atlas);

        font.glyphs = bf.glyphStorage.get();
        font.recs = bf.recStorage.get();

        for (int32_t ch = 0; ch < 256; ++ch) {
            const int32_t gridCol = ch % gridCols;
            const int32_t gridRow = ch / gridCols;
            font.glyphs[ch].value = ch;
            font.glyphs[ch].offsetX = 0;
            font.glyphs[ch].offsetY = 0;
            font.glyphs[ch].advanceX = charWidth;
            font.recs[ch].x = static_cast<float>(gridCol * charWidth);
            font.recs[ch].y = static_cast<float>(gridRow * charHeight);
            font.recs[ch].width = static_cast<float>(charWidth);
            font.recs[ch].height = static_cast<float>(charHeight);
        }
    }

    void GraphicsContext::LoadBuiltinFonts() {
        if (!m_font8.loaded) {
            CreateBuiltinFont(m_font8, 8, vga8x8);
            m_font8.charHeight = 8;
            m_font8.loaded = true;
        }
        if (!m_font16.loaded) {
            CreateBuiltinFont(m_font16, 16, vga8x16);
            m_font16.charHeight = 16;
            m_font16.loaded = true;
        }
    }

    void GraphicsContext::InitializeHardwareLayers() {
        if (m_hardwareLayerHandle != 0) {
            return;
        }
        m_hardwareLayerHandle = ImageHandleFromIndex(AcquireImageSlot());
        m_hardware1LayerHandle = ImageHandleFromIndex(AcquireImageSlot());
        const std::size_t hwIndex = ImageHandleToIndex(m_hardwareLayerHandle);
        const std::size_t hw1Index = ImageHandleToIndex(m_hardware1LayerHandle);
        m_imageModes[hwIndex] = 33;
        m_imageStates[hwIndex].mode = 33;
        m_imageModes[hw1Index] = 33;
        m_imageStates[hw1Index].mode = 33;
    }

    void GraphicsContext::UnloadBuiltinFonts() {
        if (m_font8.loaded) {
            if (m_font8.font.texture.id != 0) {
                Renderer::UnloadTexture(m_font8.font.texture.id);
            }
            m_font8.font = ::Font{};
            m_font8.glyphStorage.reset();
            m_font8.recStorage.reset();
            m_font8.loaded = false;
        }
        if (m_font16.loaded) {
            if (m_font16.font.texture.id != 0) {
                Renderer::UnloadTexture(m_font16.font.texture.id);
            }
            m_font16.font = ::Font{};
            m_font16.glyphStorage.reset();
            m_font16.recStorage.reset();
            m_font16.loaded = false;
        }
    }

    const ::Font &GraphicsContext::GetFont(int64_t fontHeight) const {
        if (fontHeight <= 8) {
            return m_font8.font;
        }
        return m_font16.font;
    }

    Color GraphicsContext::GetTextColor(uint32_t attr, const ImageState &state) const {
        uint32_t argb = attr;
        if (attr < static_cast<uint32_t>(state.palette.size())) {
            argb = state.palette[attr];
        }
        return ColorToBgra(argb);
    }

    void GraphicsContext::Init() {
        if (m_active.load()) {
            return;
        }

        if (Console::IsConsoleOnly()) {
            Error::Raise();
            return;
        }

        if (MainLoop::IsMainThread()) {
            EnsureDefaultScreenPage();

            if (!Window::Initialize(640, 480, m_title.empty() ? "QBX64" : m_title.c_str(), m_initiallyHidden, m_resizable)) {
                Error::Raise();
                return;
            }
            Renderer::Init(640, 480);

            LoadBuiltinFonts();

            m_suppressAutoCreate.store(false);
            m_active.store(true);

            // If _ACCEPTFILEDROP was requested before the window existed, apply it now.
            AcceptFileDrop(m_acceptFileDrop.load());

            const int64_t page0Handle = ImageHandleFromIndex(static_cast<std::size_t>(m_pages[0]));
            if (m_writeHandle == 0) {
                m_writeHandle = page0Handle;
            }
            if (m_readHandle == 0) {
                m_readHandle = page0Handle;
            }
            if (m_displayHandle == 0) {
                m_displayHandle = page0Handle;
            }
        } else {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Init(); });
        }
    }

    void GraphicsContext::Cleanup() {
        if (!m_active.load()) {
            return;
        }

        if (MainLoop::IsMainThread()) {
            UnloadBuiltinFonts();

            for (Texture2D &tex : m_textures) {
                if (tex.id != 0) {
                    Renderer::UnloadTexture(tex.id);
                }
            }
            m_textures.clear();
            for (RenderTexture2D &rt : m_renderTextures) {
                if (rt.id != 0) {
                    Renderer::UnloadRenderTexture({rt.id, rt.texture.id, rt.texture.width, rt.texture.height});
                }
            }
            m_renderTextures.clear();
            for (Image &img : m_images) {
                if (img.data != nullptr) {
                    FreeImageData(img);
                }
            }
            m_images.clear();
            for (Image &img : m_palettedPresentImages) {
                if (img.data != nullptr) {
                    FreeImageData(img);
                }
            }
            m_palettedPresentImages.clear();
            m_imageModes.clear();
            m_imageConsole.clear();
            m_imageStates.clear();
            m_pages.clear();
            m_freeImageIndices.clear();
            m_consoleImageHandle = 0;
            m_screenMode = -1;
            m_writeHandle = 0;
            m_readHandle = 0;
            m_displayHandle = 0;
            m_hardwareLayerHandle = 0;
            m_hardware1LayerHandle = 0;
            Renderer::Shutdown();
            Window::Shutdown();
            m_active.store(false);
        } else {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Cleanup(); });
        }
    }

    bool GraphicsContext::IsActive() const {
        return m_active.load();
    }

    void GraphicsContext::SetActive(bool active) {
        m_active.store(active);
    }

    bool GraphicsContext::IsInitiallyHidden() const {
        return m_initiallyHidden;
    }

    void GraphicsContext::SetInitiallyHidden(bool value) {
        m_initiallyHidden = value;
    }

    bool GraphicsContext::IsSuppressAutoCreate() const {
        return m_suppressAutoCreate.load();
    }

    void GraphicsContext::SetSuppressAutoCreate(bool value) {
        m_suppressAutoCreate.store(value);
    }

    bool GraphicsContext::IsResizable() const {
        return m_resizable;
    }

    void GraphicsContext::SetResizable(bool value) {
        m_resizable = value;
    }

    const std::string &GraphicsContext::GetTitle() const {
        return m_title;
    }

    void GraphicsContext::SetTitle(std::string title) {
        m_title = std::move(title);
        if (Window::IsInitialized()) {
            Window::SetTitle(m_title);
        }
    }

    int64_t GraphicsContext::GetIcon() const {
        return m_icon;
    }

    void GraphicsContext::SetIcon(int64_t icon) {
        m_icon = icon;
    }

    std::mutex &GraphicsContext::TextMutex() {
        return m_textMutex;
    }

    std::vector<Image> &GraphicsContext::Images() {
        return m_images;
    }

    std::vector<int64_t> &GraphicsContext::ImageModes() {
        return m_imageModes;
    }

    std::vector<Texture2D> &GraphicsContext::Textures() {
        return m_textures;
    }

    std::vector<std::size_t> &GraphicsContext::FreeImageIndices() {
        return m_freeImageIndices;
    }

    std::vector<uint8_t> &GraphicsContext::ImageConsole() {
        return m_imageConsole;
    }

    std::vector<GraphicsContext::ImageState> &GraphicsContext::ImageStates() {
        return m_imageStates;
    }

    void GraphicsContext::EnsureDefaultScreenPage() {
        if (!m_pages.empty()) {
            return;
        }

        if (Console::IsConsoleOnly()) {
            // In console-only mode there is no program screen page; the
            // console image is created separately by InitializeConsoleImage.
            if (m_consoleImageHandle == 0) {
                InitializeConsoleImage();
            }
            return;
        }

        // Create a single default SCREEN 0 text page when no screen exists yet.
        if (m_screenMode < 0) {
            m_screenMode = 0;
        }
        GetPageIndex(0);

        const int64_t page0Handle = ImageHandleFromIndex(static_cast<std::size_t>(m_pages[0]));
        if (m_writeHandle == 0) {
            m_writeHandle = page0Handle;
        }
        if (m_readHandle == 0) {
            m_readHandle = page0Handle;
        }
        if (m_displayHandle == 0) {
            m_displayHandle = page0Handle;
        }
    }

    void GraphicsContext::EnsureImageSlot(std::size_t index) {
        if (index < m_images.size()) {
            return;
        }
        while (m_images.size() <= index) {
            m_images.emplace_back();
            m_imageModes.emplace_back(32);
            m_textures.emplace_back();
            m_renderTextures.emplace_back();
            m_imageConsole.push_back(0);
            m_imageStates.emplace_back();
        }
    }

    std::size_t GraphicsContext::AcquireImageSlot() {
        if (!m_freeImageIndices.empty()) {
            const std::size_t index = m_freeImageIndices.back();
            m_freeImageIndices.pop_back();
            m_imageModes[index] = 32;
            m_imageConsole[index] = 0;
            m_imageStates[index] = ImageState{};
            if (index < m_renderTextures.size()) {
                m_renderTextures[index] = RenderTexture2D{};
            }
            if (index < m_palettedPresentImages.size()) {
                m_palettedPresentImages[index] = Image{};
            }
            return index;
        }
        m_images.emplace_back();
        m_imageModes.emplace_back(32);
        m_textures.emplace_back();
        m_renderTextures.emplace_back();
        m_palettedPresentImages.emplace_back();
        m_imageConsole.push_back(0);
        m_imageStates.emplace_back();
        return m_images.size() - 1;
    }

    void GraphicsContext::ReleaseImageSlot(std::size_t index) {
        if (index >= m_images.size()) {
            return;
        }
        // ReleaseImageSlot only resets the slot and recycles the index.  The
        // caller (e.g. FreeImage, FreeScreenPages, or the per-method
        // qbx_freeimage.cpp) is responsible for unloading the Raylib image and
        // texture first.
        m_images[index] = Image{};
        m_imageModes[index] = -1;
        if (index < m_textures.size()) {
            m_textures[index] = Texture2D{};
        }
        if (index < m_renderTextures.size()) {
            m_renderTextures[index] = RenderTexture2D{};
        }
        if (index < m_palettedPresentImages.size()) {
            m_palettedPresentImages[index] = Image{};
        }
        m_imageConsole[index] = 0;
        m_imageStates[index] = ImageState{};
        m_freeImageIndices.push_back(index);
    }

    Image &GraphicsContext::GetImage(int64_t handle) {
        if (m_images.empty()) {
            EnsureDefaultScreenPage();
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_images.size() && m_imageModes[index] == 0) {
            // Text-mode pages are rendered from the text buffer, not pixel data.
            static Image s_nullImage{};
            return s_nullImage;
        }
        if (index < m_images.size() && m_images[index].data != nullptr) {
            return m_images[index];
        }
        return m_images[0];
    }

    Texture2D &GraphicsContext::GetTexture(int64_t handle) {
        if (m_textures.size() < m_images.size()) {
            m_textures.resize(m_images.size());
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_textures.size() || (index < m_imageModes.size() && m_imageModes[index] == 0)) {
            static Texture2D s_nullTexture{};
            return s_nullTexture;
        }
        Texture2D &tex = m_textures[index];
        if (tex.id == 0 && index < m_images.size() && m_images[index].data != nullptr) {
            if (index < m_imageModes.size() && IsPalettedMode(m_imageModes[index])) {
                UpdatePalettedTexture(index);
            } else {
                const Image &src = m_images[index];
                tex.id = Renderer::LoadTextureFromImage(ToRaylibImage(src));
                tex.width = src.width;
                tex.height = src.height;
                tex.mipmaps = 1;
                tex.format = src.format;
            }
        }
        return tex;
    }

    RenderTexture2D &GraphicsContext::GetRenderTexture(int64_t handle) {
        if (m_renderTextures.size() < m_images.size()) {
            m_renderTextures.resize(m_images.size());
        }
        const std::size_t index = ImageHandleToIndex(handle);
        static RenderTexture2D s_nullRenderTexture{};
        if (index >= m_renderTextures.size()) {
            return s_nullRenderTexture;
        }
        return m_renderTextures[index];
    }

    GraphicsContext::ImageState &GraphicsContext::GetImageState(int64_t handle) {
        if (m_imageStates.empty()) {
            EnsureDefaultScreenPage();
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageStates.size()) {
            return m_imageStates[index];
        }
        return m_imageStates[0];
    }

    const GraphicsContext::ImageState &GraphicsContext::GetImageState(int64_t handle) const {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageStates.size()) {
            return m_imageStates[index];
        }
        static const ImageState s_defaultState{};
        return s_defaultState;
    }

    int64_t GraphicsContext::GetMode(int64_t handle) const {
        if (m_imageModes.empty()) {
            return 32;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageModes.size()) {
            return m_imageModes[index];
        }
        return m_imageModes[0];
    }

    void GraphicsContext::SetMode(int64_t handle, int64_t mode) {
        GetImageState(handle); // ensure storage exists
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageModes.size()) {
            m_imageModes[index] = mode;
            m_imageStates[index].mode = mode;
        }
    }

    int64_t GraphicsContext::ImageHandleFromIndex(std::size_t index) const {
        // Public image handles are valid only when less than -1.  Map internal
        // index 0 to -2, 1 to -3, etc., so every valid handle is < -1.
        return -(static_cast<int64_t>(index) + 2);
    }

    std::size_t GraphicsContext::ImageHandleToIndex(int64_t handle) const {
        if (handle == 0) {
            if (!m_pages.empty() && m_pages[0] >= 0) {
                return static_cast<std::size_t>(m_pages[0]);
            }
            if (m_consoleImageHandle != 0) {
                return m_consoleImageIndex;
            }
            return 0;
        }
        if (handle > 0) {
            // Positive values are page numbers.
            if (static_cast<std::size_t>(handle) < m_pages.size()) {
                const int64_t pageIndex = m_pages[static_cast<std::size_t>(handle)];
                if (pageIndex >= 0) {
                    return static_cast<std::size_t>(pageIndex);
                }
            }
            return 0;
        }
        // Negative handles (valid when < -1) map to internal indices.
        const int64_t idx = -handle - 2;
        if (idx >= 0 && static_cast<std::size_t>(idx) < m_images.size()) {
            return static_cast<std::size_t>(idx);
        }
        return 0;
    }

    bool GraphicsContext::IsImageHandleValid(int64_t handle) const {
        if (handle == -1 || handle >= 0) {
            return false;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size()) {
            return false;
        }
        if (m_imageModes[index] == 0 || m_imageModes[index] == 33) {
            return true;
        }
        return m_images[index].data != nullptr;
    }

    bool GraphicsContext::IsHardwareImage(int64_t handle) const {
        if (handle == -1 || handle >= 0) {
            return false;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_imageModes.size()) {
            return false;
        }
        return m_imageModes[index] == 33;
    }

    std::size_t GraphicsContext::GetPageIndex(int64_t pageNumber) {
        if (pageNumber < 0) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }

        if (pageNumber == 0 && m_pages.empty() && m_consoleImageHandle != 0 && Console::IsConsoleOnly()) {
            return m_consoleImageIndex;
        }

        if (static_cast<std::size_t>(pageNumber) >= m_pages.size()) {
            m_pages.resize(static_cast<std::size_t>(pageNumber) + 1, -1);
        }
        int64_t &idx = m_pages[static_cast<std::size_t>(pageNumber)];
        if (idx == -1) {
            int64_t w = 80;
            int64_t h = 25;
            int32_t bpp = 0;
            if (!m_pages.empty() && m_pages[0] != -1) {
                const std::size_t ref = static_cast<std::size_t>(m_pages[0]);
                w = m_imageStates[ref].width;
                h = m_imageStates[ref].height;
                bpp = static_cast<int32_t>(m_imageModes[ref]);
            } else if (m_screenMode > 0) {
                if (!GetModeDimensions(m_screenMode, w, h)) {
                    w = 640;
                    h = 480;
                }
                bpp = (m_screenMode == 256) ? 256 : 32;
            }
            if (m_screenMode < 0) {
                m_screenMode = 0;
            }
            if (bpp == 0) {
                idx = static_cast<int64_t>(CreateTextSurface(w, h));
            } else {
                const int64_t handle = NewImage(w, h, bpp);
                idx = static_cast<int64_t>(ImageHandleToIndex(handle));
            }
            m_imageStates[static_cast<std::size_t>(idx)].isScreenPage = true;
        }
        if (idx < 0) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        return static_cast<std::size_t>(idx);
    }

    int64_t GraphicsContext::ResolveHandle(int64_t handle) {
        if (handle == 0 || handle > 0) {
            return ImageHandleFromIndex(GetPageIndex(handle));
        }
        // Negative handles are direct internal index references.
        if (IsImageHandleValid(handle)) {
            return handle;
        }
        Error::Raise(Error::Code::InvalidHandle);
        return 0;
    }

    int64_t GraphicsContext::InitializeConsoleImage() {
        if (m_consoleImageHandle != 0) {
            return m_consoleImageHandle;
        }
        m_consoleImageIndex = m_images.empty() ? 0 : AcquireImageSlot();
        CreateTextSurfaceAt(m_consoleImageIndex, 80, 25);
        m_imageConsole[m_consoleImageIndex] = 1;
        m_imageStates[m_consoleImageIndex].isConsole = true;
        m_consoleImageHandle = ImageHandleFromIndex(m_consoleImageIndex);
        return m_consoleImageHandle;
    }

    int64_t GraphicsContext::ConsoleImageHandle() const {
        return m_consoleImageHandle;
    }

    bool GraphicsContext::IsConsoleImage(int64_t handle) const {
        const std::size_t index = ImageHandleToIndex(handle);
        return index < m_imageConsole.size() && m_imageConsole[index] != 0;
    }

    int64_t GraphicsContext::HardwareLayerHandle() const {
        return m_hardwareLayerHandle;
    }

    int64_t GraphicsContext::Hardware1LayerHandle() const {
        return m_hardware1LayerHandle;
    }

    int64_t GraphicsContext::GetScreenMode() const {
        return m_screenMode;
    }

    void GraphicsContext::FreeScreenPages() {
        for (int64_t idx : m_pages) {
            if (idx < 0) {
                continue;
            }
            const std::size_t index = static_cast<std::size_t>(idx);
            if (m_keepPage0 && index == static_cast<std::size_t>(m_pages[0])) {
                // A user image promoted to the screen by SCREEN <handle> is no longer
                // owned as a screen page once the screen changes.
                m_imageStates[index].isScreenPage = false;
                continue;
            }
            if (index < m_images.size() && (m_images[index].data != nullptr || m_imageModes[index] == 0)) {
                if (m_imageConsole[index] == 0 && !m_imageStates[index].isConsole) {
                    if (m_images[index].data != nullptr) {
                        FreeImageData(m_images[index]);
                    }
                    if (index < m_palettedPresentImages.size() && m_palettedPresentImages[index].data != nullptr) {
                        FreeImageData(m_palettedPresentImages[index]);
                    }
                    if (index < m_textures.size() && m_textures[index].id != 0) {
                        MainLoop::RunOnMainThread([tex = m_textures[index]]() { Renderer::UnloadTexture(tex.id); });
                    }
                    ReleaseImageSlot(index);
                }
            }
        }
        m_pages.clear();
        m_keepPage0 = false;
    }

    void GraphicsContext::CreateTextSurfaceAt(std::size_t index, int64_t cols, int64_t rows) {
        EnsureImageSlot(index);

        // Allocate a tiny placeholder image so legacy GetWidth/GetHeight helpers
        // (which check img.data) see the slot as valid.  The mode is 0, so
        // GetImage and Present use the text buffer rather than the pixel data.
        Image img = CreateImage(1, 1, ColorTransparent);
        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = 0;

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = 0;
        state.textCols = cols;
        state.textRows = rows;
        state.fontWidth = m_fontWidth;
        state.fontHeight = m_fontHeight;
        state.textFg = 7;
        state.textBg = 0;
        state.blinkEnabled = true;
        state.blendEnabled = false;
        state.palette = GraphicsContext::DefaultPalette(0);
        state.textBuffer.assign(static_cast<std::size_t>(cols * rows), TextCell{' ', 7, 0});
        state.width = cols;
        state.height = rows;
        UpdateTextColors(state);
    }

    std::size_t GraphicsContext::CreateTextSurface(int64_t cols, int64_t rows) {
        const std::size_t index = AcquireImageSlot();
        CreateTextSurfaceAt(index, cols, rows);
        return index;
    }

    void GraphicsContext::CreateScreenPagesForMode(int32_t mode) {
        int64_t w = 0;
        int64_t h = 0;
        int32_t bpp = mode;
        if (mode == 0) {
            w = 80;
            h = 25;
            bpp = 0;
        } else {
            if (!GetModeDimensions(mode, w, h)) {
                w = 640;
                h = 480;
            }
        }

        const int32_t pageCount = GetModePageCount(mode);
        m_pages.assign(pageCount, -1);

        for (int32_t i = 0; i < pageCount; ++i) {
            std::size_t index = 0;
            if (mode == 0) {
                index = CreateTextSurface(w, h);
            } else {
                const int64_t handle = NewImage(w, h, bpp);
                if (handle == 0) {
                    Error::Raise();
                    return;
                }
                index = ImageHandleToIndex(handle);
            }
            m_pages[static_cast<std::size_t>(i)] = static_cast<int64_t>(index);
            m_imageStates[index].isScreenPage = true;
        }
    }

    void GraphicsContext::Screen(std::optional<int32_t> mode, std::optional<int32_t> activePage, std::optional<int32_t> visualPage) {
        if (Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { Screen(mode, activePage, visualPage); });
            return;
        }

        if (Console::IsConsoleOnly()) {
            // SCREEN 0 (or a no-argument SCREEN call) is a no-op in console-only mode;
            // any other mode is illegal when only the terminal is available.
            if (!mode.has_value() || mode.value() == 0) {
                return;
            }
            Error::Raise();
            return;
        }

        if (mode.has_value() && !m_active.load()) {
            Init();
        }

        if (!m_active.load() && (activePage.has_value() || visualPage.has_value())) {
            Error::Raise();
            return;
        }

        if (mode.has_value()) {
            const int32_t m = mode.value();
            if (m == 0) {
                FreeScreenPages();
                m_screenMode = 0;
                m_keepPage0 = false;
                CreateScreenPagesForMode(0);
                const std::size_t index0 = static_cast<std::size_t>(m_pages[0]);
                const ImageState &state = m_imageStates[index0];
                Window::SetSize(static_cast<int>(state.textCols * state.fontWidth), static_cast<int>(state.textRows * state.fontHeight));
                m_writeHandle = ImageHandleFromIndex(index0);
                m_readHandle = m_writeHandle;
                m_displayHandle = m_writeHandle;
            } else if (m > 0) {
                FreeScreenPages();
                m_screenMode = m;
                m_keepPage0 = false;
                CreateScreenPagesForMode(m);
                const std::size_t index0 = static_cast<std::size_t>(m_pages[0]);
                const int64_t w = m_imageStates[index0].width;
                const int64_t h = m_imageStates[index0].height;
                Window::SetSize(static_cast<int>(w), static_cast<int>(h));
                m_writeHandle = ImageHandleFromIndex(index0);
                m_readHandle = m_writeHandle;
                m_displayHandle = m_writeHandle;
            } else {
                const int64_t handle = static_cast<int64_t>(m);
                if (!IsImageHandleValid(handle)) {
                    Error::Raise(Error::Code::InvalidHandle);
                    return;
                }
                FreeScreenPages();
                const std::size_t index = ImageHandleToIndex(handle);
                m_screenMode = m_imageModes[index];
                m_pages.push_back(static_cast<int64_t>(index));
                m_imageStates[index].isScreenPage = true;
                m_keepPage0 = true; // do not free the user-owned image when the next SCREEN statement runs
                int64_t w = m_images[index].width;
                int64_t h = m_images[index].height;
                if (m_imageModes[index] == 0) {
                    w = m_imageStates[index].textCols * m_imageStates[index].fontWidth;
                    h = m_imageStates[index].textRows * m_imageStates[index].fontHeight;
                }
                Window::SetSize(static_cast<int>(w), static_cast<int>(h));
                const int64_t internalHandle = ImageHandleFromIndex(index);
                m_writeHandle = internalHandle;
                m_readHandle = internalHandle;
                m_displayHandle = internalHandle;
            }
        }

        if (activePage.has_value() || visualPage.has_value()) {
            int64_t maxPage = 0;
            if (activePage.has_value() && activePage.value() > maxPage) {
                maxPage = activePage.value();
            }
            if (visualPage.has_value() && visualPage.value() > maxPage) {
                maxPage = visualPage.value();
            }
            // validatepage() semantics: ensure all pages from 0 to maxPage exist by
            // cloning page 0's dimensions, mode and font.
            ResolveHandle(maxPage);
            if (activePage.has_value() && !Error::IsPending()) {
                m_writeHandle = ResolveHandle(activePage.value());
                m_readHandle = m_writeHandle;
            }
            if (visualPage.has_value() && !Error::IsPending()) {
                m_displayHandle = ResolveHandle(visualPage.value());
            }
        }
    }

    void GraphicsContext::PCopy(int64_t src, int64_t dst) {
        if (Error::IsPending()) {
            return;
        }

        const std::size_t srcIndex = ImageHandleToIndex(ResolveHandle(src));
        const std::size_t dstIndex = ImageHandleToIndex(ResolveHandle(dst));

        if (srcIndex >= m_images.size() || dstIndex >= m_images.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        if (m_imageModes[srcIndex] != m_imageModes[dstIndex]) {
            Error::Raise();
            return;
        }

        if (m_imageModes[srcIndex] == 0) {
            CopyTextCells(srcIndex, dstIndex);
        } else {
            if (m_images[srcIndex].width != m_images[dstIndex].width || m_images[srcIndex].height != m_images[dstIndex].height) {
                Error::Raise();
                return;
            }
            CopyImagePixels(srcIndex, dstIndex);
        }
    }

    void GraphicsContext::Dest(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        m_writeHandle = ResolveHandle(handle);
    }

    void GraphicsContext::Source(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        m_readHandle = ResolveHandle(handle);
    }

    int64_t GraphicsContext::GetDest() const {
        return m_writeHandle;
    }

    int64_t GraphicsContext::GetSource() const {
        return m_readHandle;
    }

    int64_t GraphicsContext::GetDisplayHandle() const {
        return m_displayHandle;
    }

    void GraphicsContext::SetDisplayHandle(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        if (handle == 0 || IsImageHandleValid(handle)) {
            m_displayHandle = handle;
        } else {
            Error::Raise(Error::Code::InvalidHandle);
        }
    }

    void GraphicsContext::Present() {
        if (!m_active.load()) {
            return;
        }

        if (IsConsoleImage(m_displayHandle)) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Present(); });
            return;
        }

        if (IsTextMode(m_displayHandle)) {
            std::lock_guard<std::mutex> lock(m_textMutex);
            const std::size_t index = ImageHandleToIndex(m_displayHandle);
            if (index >= m_imageStates.size()) {
                return;
            }
            const ImageState &state = m_imageStates[index];
            const ::Font &font = GetFont(state.fontHeight);
            const int32_t cellW = static_cast<int32_t>(state.fontWidth);
            const int32_t cellH = static_cast<int32_t>(state.fontHeight);

            const auto effectiveFg = [](uint8_t fg) { return static_cast<uint8_t>(fg & 0x0F); };
            const auto effectiveBg = [&state](uint8_t fg, uint8_t bg) {
                return static_cast<uint8_t>((bg & 0x07) | (state.blinkEnabled ? 0 : ((fg & 0x10) ? 8 : 0)));
            };
            const Color defaultBg = GetTextColor(effectiveBg(state.textFg, state.textBg), state);

            Renderer::SetViewport(static_cast<int>(state.textCols * cellW), static_cast<int>(state.textRows * cellH));
            Renderer::BeginFrame();
            Renderer::Clear(BgraColorToValue(defaultBg));

            for (int64_t row = 0; row < state.textRows; ++row) {
                for (int64_t col = 0; col < state.textCols; ++col) {
                    const TextCell &cell = state.textBuffer[static_cast<std::size_t>(row * state.textCols + col)];
                    const int32_t x = static_cast<int32_t>(col * cellW);
                    const int32_t y = static_cast<int32_t>(row * cellH);

                    const Color cellBg = GetTextColor(effectiveBg(cell.fg, cell.bg), state);
                    if (cellBg.r != defaultBg.r || cellBg.g != defaultBg.g || cellBg.b != defaultBg.b || cellBg.a != defaultBg.a) {
                        Renderer::DrawRectangle(x, y, cellW, cellH, BgraColorToValue(cellBg));
                    }

                    if (cell.ch != ' ' && cell.ch != 0) {
                        Renderer::DrawTextCodepoint(font, static_cast<int32_t>(cell.ch), static_cast<float>(x), static_cast<float>(y),
                                                    static_cast<float>(state.fontHeight), BgraColorToValue(GetTextColor(effectiveFg(cell.fg), state)));
                    }
                }
            }

            Renderer::EndFrame();
            Window::SwapBuffers();
            m_imageStates[index].textDirty = false;
        } else {
            const std::size_t displayIndex = ImageHandleToIndex(m_displayHandle);
            Image &img = GetImage(m_displayHandle);
            Texture2D &tex = GetTexture(m_displayHandle);
            if (tex.id != 0 && img.data != nullptr) {
                if (displayIndex < m_imageModes.size() && IsPalettedMode(m_imageModes[displayIndex])) {
                    UpdatePalettedTexture(displayIndex);
                } else {
                    Renderer::UpdateTexture(tex.id, 0, 0, img.width, img.height, img.data, img.format);
                }
            }

            std::vector<int32_t> order;
            {
                std::lock_guard<std::mutex> lock(m_displayOrderMutex);
                order = m_displayOrder;
            }

            // Ensure hardware layer surfaces are sized to the display surface before
            // the render batch is opened by BeginFrame().
            if (m_hardwareLayerHandle == 0) {
                InitializeHardwareLayers();
            }

            const int64_t displayW = GetWidth(m_displayHandle);
            const int64_t displayH = GetHeight(m_displayHandle);
            EnsureHardwareLayerSize(m_hardwareLayerHandle, displayW, displayH);
            EnsureHardwareLayerSize(m_hardware1LayerHandle, displayW, displayH);

            Renderer::SetViewport(static_cast<int>(displayW), static_cast<int>(displayH));
            Renderer::BeginFrame();
            Renderer::Clear(ColorBlack);
            for (int32_t layer : order) {
                switch (layer) {
                case static_cast<int32_t>(DisplayLayer::Software): { // _SOFTWARE
                    if (tex.id != 0) {
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(tex.width), -static_cast<float>(tex.height)};
                        Renderer::DrawTexture(tex.id, tex.width, tex.height, src, 0.0f, 0.0f, ColorWhite);
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::Hardware): { // _HARDWARE
                    RenderTexture2D &rt = GetRenderTexture(m_hardwareLayerHandle);
                    if (rt.id != 0) {
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(rt.texture.width), -static_cast<float>(rt.texture.height)};
                        Renderer::DrawTexture(rt.texture.id, rt.texture.width, rt.texture.height, src, 0.0f, 0.0f, ColorWhite);
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::Hardware1): { // _HARDWARE1
                    RenderTexture2D &rt = GetRenderTexture(m_hardware1LayerHandle);
                    if (rt.id != 0) {
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(rt.texture.width), -static_cast<float>(rt.texture.height)};
                        Renderer::DrawTexture(rt.texture.id, rt.texture.width, rt.texture.height, src, 0.0f, 0.0f, ColorWhite);
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::GlRender): // _GLRENDER
                    QBX::Gl::Render();
                    break;
                }
            }
            Renderer::EndFrame();
            Window::SwapBuffers();

            // _DISPLAY automatically clears the primary surface's depth buffer.
            auto displayDepth = GetDepthBuffer(m_displayHandle);
            if (displayDepth.data != nullptr) {
                std::fill(displayDepth.data, displayDepth.data + static_cast<std::size_t>(displayDepth.width) * static_cast<std::size_t>(displayDepth.height), 0.0f);
            }
        }
    }

    void GraphicsContext::SetDisplayOrder(const std::vector<int32_t> &layers) {
        std::vector<int32_t> filtered;
        filtered.reserve(layers.size());
        for (int32_t layer : layers) {
            if (layer >= 0 && layer <= 3) {
                filtered.push_back(layer);
            }
        }
        std::lock_guard<std::mutex> lock(m_displayOrderMutex);
        m_displayOrder = filtered.empty() ? std::vector<int32_t>{
                                                static_cast<int32_t>(DisplayLayer::Software),
                                                static_cast<int32_t>(DisplayLayer::Hardware),
                                                static_cast<int32_t>(DisplayLayer::GlRender),
                                                static_cast<int32_t>(DisplayLayer::Hardware1),
                                            }
                                            : filtered;
    }

    std::vector<int32_t> GraphicsContext::GetDisplayOrder() const {
        std::lock_guard<std::mutex> lock(m_displayOrderMutex);
        return m_displayOrder;
    }

    bool GraphicsContext::AutoDisplay() const {
        return m_autoDisplay.load();
    }

    void GraphicsContext::SetAutoDisplay(bool enabled) {
        m_autoDisplay.store(enabled);
    }

    int64_t GraphicsContext::GetWidth(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return m_imageStates[index].textCols;
        }
        return static_cast<int64_t>(m_images[index].width);
    }

    int64_t GraphicsContext::GetHeight(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return m_imageStates[index].textRows;
        }
        return static_cast<int64_t>(m_images[index].height);
    }

    int64_t GraphicsContext::GetPixelSize(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return 0;
        }
        const Image &img = m_images[index];
        if (img.width <= 0 || img.height <= 0) {
            return 0;
        }
        const int64_t bytes =
            static_cast<int64_t>(QBX::GetPixelDataSize(img.width, img.height, img.format)) / (static_cast<int64_t>(img.width) * static_cast<int64_t>(img.height));
        return bytes > 0 ? bytes : 0;
    }

    bool GraphicsContext::IsPalettedMode(int64_t mode) {
        return mode != 0 && mode != 32 && mode != 33;
    }

    int32_t GraphicsContext::GetModePixelSize(int64_t mode) {
        if (mode == 0) {
            return 0;
        }
        if (mode == 32 || mode == 33) {
            return 4;
        }
        return 1;
    }

    int32_t GraphicsContext::GetPaletteSize(int64_t mode) {
        switch (mode) {
        case 0:
            return 16;
        case 1:
        case 10:
            return 4;
        case 2:
        case 11:
            return 2;
        case 7:
        case 8:
        case 9:
        case 12:
            return 16;
        case 13:
        case 256:
            return 256;
        default:
            return 16;
        }
    }

    std::vector<uint32_t> GraphicsContext::DefaultPalette(int64_t mode) {
        return BuildDefaultPalette(static_cast<int32_t>(mode));
    }

    void GraphicsContext::SetBlendEnabled(int64_t handle, bool enabled) {
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const int64_t pixelSize = GetPixelSize(target);
        if (pixelSize != 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        ImageState &state = GetImageState(target);
        state.blendEnabled = enabled;
    }

    bool GraphicsContext::GetBlendEnabled(int64_t handle) {
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const int64_t pixelSize = GetPixelSize(target);
        if (pixelSize != 4) {
            return false;
        }
        ImageState &state = GetImageState(target);
        return state.blendEnabled;
    }

    void GraphicsContext::DepthBuffer(int32_t mode, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }

        if (handle == -1) {
            handle = m_writeHandle;
        }

        const int64_t resolved = ResolveHandle(handle);
        if (Error::IsPending()) {
            return;
        }

        const int64_t pixelSize = GetPixelSize(resolved);
        if (pixelSize != 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        ImageState &state = GetImageState(resolved);
        if (mode == 3) { // _CLEAR
            if (state.depthBuffer) {
                std::fill(state.depthBuffer->begin(), state.depthBuffer->end(), 0.0f);
            }
            return;
        }

        switch (mode) {
        case 0:
            state.depthBufferMode = DepthBufferMode::Off;
            break;
        case 1:
            state.depthBufferMode = DepthBufferMode::On;
            break;
        case 2:
            state.depthBufferMode = DepthBufferMode::Locked;
            break;
        default:
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
    }

    GraphicsContext::DepthBufferInfo GraphicsContext::GetDepthBuffer(int64_t handle) {
        if (handle == -1) {
            handle = m_writeHandle;
        }

        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_imageStates.size()) {
            return {};
        }

        ImageState &state = m_imageStates[index];
        if (state.depthBufferMode == DepthBufferMode::Off) {
            return {nullptr, 0, 0, DepthBufferMode::Off};
        }

        if (index >= m_images.size() || m_images[index].data == nullptr || m_images[index].width <= 0 || m_images[index].height <= 0) {
            return {nullptr, 0, 0, state.depthBufferMode};
        }

        const Image &img = m_images[index];
        const std::size_t count = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
        if (!state.depthBuffer) {
            state.depthBuffer.emplace(count, 0.0f);
        } else if (state.depthBuffer->size() != count) {
            state.depthBuffer->assign(count, 0.0f);
        }

        return {state.depthBuffer->data(), img.width, img.height, state.depthBufferMode};
    }

    void GraphicsContext::SetBlinkEnabled(bool enabled) {
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        state.blinkEnabled = enabled;
        if (state.mode == 0) {
            UpdateTextColors(state);
        }
    }

    bool GraphicsContext::IsBlinkEnabled() const {
        if (Error::IsPending()) {
            return true;
        }
        const ImageState &state = GetImageState(m_writeHandle);
        return state.blinkEnabled;
    }

    bool GraphicsContext::IsTextMode(int64_t handle) const {
        return GetMode(handle) == 0;
    }

    void GraphicsContext::PaletteColor(int32_t attribute, uint32_t newColor, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        if (!IsPalettedMode(state.mode) || attribute < 0 || attribute >= static_cast<int32_t>(state.palette.size())) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        state.palette[static_cast<std::size_t>(attribute)] = newColor;
        if (state.mode == 0) {
            UpdateTextColors(state);
            state.textDirty = true;
        }
    }

    uint32_t GraphicsContext::PaletteColor(int32_t attribute, int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        const ImageState &state = m_imageStates[index];
        if (!IsPalettedMode(state.mode) || attribute < 0 || attribute >= static_cast<int32_t>(state.palette.size())) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return state.palette[static_cast<std::size_t>(attribute)];
    }

    void GraphicsContext::ClearColor(std::optional<uint32_t> color, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        if (color.has_value()) {
            state.clearColor = color.value();
        } else {
            state.clearColor.reset();
        }
    }

    int64_t GraphicsContext::ClearColor(int64_t handle) const {
        if (Error::IsPending()) {
            return -1;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return -1;
        }
        const ImageState &state = m_imageStates[index];
        if (state.clearColor.has_value()) {
            return static_cast<int64_t>(state.clearColor.value());
        }
        return -1;
    }

    bool GraphicsContext::HasClearColor(int64_t handle) const {
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            return false;
        }
        return m_imageStates[index].clearColor.has_value();
    }

    uint32_t GraphicsContext::DefaultColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        return m_imageStates[index].foregroundColor;
    }

    void GraphicsContext::CopyPalette(int64_t sourceHandle, int64_t destHandle) {
        if (Error::IsPending()) {
            return;
        }
        const std::size_t srcIndex = ImageHandleToIndex(sourceHandle);
        const std::size_t dstIndex = ImageHandleToIndex(destHandle);
        if (srcIndex >= m_imageStates.size() || dstIndex >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        const ImageState &srcState = m_imageStates[srcIndex];
        ImageState &dstState = m_imageStates[dstIndex];
        if (!IsPalettedMode(srcState.mode) || !IsPalettedMode(dstState.mode)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        dstState.palette = srcState.palette;
    }

    void GraphicsContext::UpdatePalettedTexture(std::size_t index) {
        if (index >= m_images.size() || index >= m_imageStates.size() || index >= m_imageModes.size()) {
            return;
        }
        Image &src = m_images[index];
        if (src.data == nullptr || src.format != PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            return;
        }

        if (m_palettedPresentImages.size() < m_images.size()) {
            m_palettedPresentImages.resize(m_images.size());
        }
        if (m_textures.size() < m_images.size()) {
            m_textures.resize(m_images.size());
        }

        Image &dst = m_palettedPresentImages[index];
        const int32_t w = src.width;
        const int32_t h = src.height;
        if (dst.data == nullptr || dst.width != w || dst.height != h || dst.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            if (dst.data != nullptr) {
                FreeImageData(dst);
            }
            dst = CreateImage(w, h, ColorTransparent);
        }

        const ImageState &state = m_imageStates[index];
        const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
        uint32_t *dstPixels = static_cast<uint32_t *>(dst.data);
        const std::size_t pixelCount = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        const uint32_t *palette = state.palette.empty() ? nullptr : state.palette.data();
        const std::size_t paletteSize = state.palette.size();

        for (std::size_t i = 0; i < pixelCount; ++i) {
            const uint8_t idx = srcPixels[i];
            dstPixels[i] = (idx < paletteSize && palette != nullptr) ? palette[idx] : PackColor(0, 0, 0);
        }

        Texture2D &tex = m_textures[index];
        if (tex.id == 0) {
            tex.id = Renderer::LoadTextureFromImage(ToRaylibImage(dst));
            tex.width = dst.width;
            tex.height = dst.height;
            tex.mipmaps = 1;
            tex.format = dst.format;
        } else {
            Renderer::UpdateTexture(tex.id, 0, 0, dst.width, dst.height, dst.data, dst.format);
        }
    }

    float GraphicsContext::GetDrawCursorX() const {
        return m_drawCursorX;
    }

    float GraphicsContext::GetDrawCursorY() const {
        return m_drawCursorY;
    }

    void GraphicsContext::SetDrawCursor(float x, float y) {
        m_drawCursorX = x;
        m_drawCursorY = y;
    }

    void GraphicsContext::Width(int64_t cols, int64_t rows) {
        if (Error::IsPending()) {
            return;
        }
        if (cols < 1 || rows < 1) {
            Error::Raise();
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { Width(cols, rows); });
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        {
            std::lock_guard<std::mutex> lock(m_textMutex);
            state.textCols = cols;
            state.textRows = rows;
            state.textBuffer.assign(static_cast<std::size_t>(cols * rows), TextCell{' ', state.textFg, state.textBg});
            if (state.cursorCol > cols) {
                state.cursorCol = cols;
            }
            if (state.cursorRow > rows) {
                state.cursorRow = rows;
            }
            if (state.cursorCol < 1) {
                state.cursorCol = 1;
            }
            if (state.cursorRow < 1) {
                state.cursorRow = 1;
            }
            state.textDirty = true;
        }

        Window::SetSize(static_cast<int>(cols * state.fontWidth), static_cast<int>(rows * state.fontHeight));
    }

    void GraphicsContext::Locate(int64_t row, int64_t col, int32_t visible) {
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        if (row > 0) {
            state.cursorRow = row;
            if (state.cursorRow > state.textRows) {
                state.cursorRow = state.textRows;
            }
            if (state.cursorRow < 1) {
                state.cursorRow = 1;
            }
        }
        if (col > 0) {
            state.cursorCol = col;
            if (state.cursorCol > state.textCols) {
                state.cursorCol = state.textCols;
            }
            if (state.cursorCol < 1) {
                state.cursorCol = 1;
            }
        }
        if (visible == 0) {
            state.cursorVisible = false;
        } else if (visible > 0) {
            state.cursorVisible = true;
        }
    }

    void GraphicsContext::SetColor(int32_t fg, int32_t bg, int32_t border) {
        (void)border;
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        std::lock_guard<std::mutex> lock(m_textMutex);
        if (state.mode == 0) {
            if (fg >= 0 && fg <= 255) {
                state.textFg = static_cast<uint8_t>(fg);
            }
            if (bg >= 0 && bg <= 255) {
                state.textBg = static_cast<uint8_t>(bg);
            }
            UpdateTextColors(state);
        } else {
            if (fg != -1) {
                state.foregroundColor = static_cast<uint32_t>(fg);
            }
            if (bg != -1) {
                state.backgroundColor = static_cast<uint32_t>(bg);
            }
        }
    }

    void GraphicsContext::Font(int64_t fontHeight) {
        if (Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { Font(fontHeight); });
            return;
        }

        const int64_t newHeight = (fontHeight <= 8) ? 8 : 16;
        if (newHeight == m_fontHeight) {
            return;
        }
        m_fontHeight = newHeight;
        m_fontWidth = 8;

        {
            std::lock_guard<std::mutex> lock(m_textMutex);
            for (ImageState &state : m_imageStates) {
                if (state.mode == 0) {
                    state.fontWidth = m_fontWidth;
                    state.fontHeight = m_fontHeight;
                    state.textDirty = true;
                }
            }
        }

        const ImageState &state = GetImageState(m_writeHandle);
        if (state.mode == 0) {
            Window::SetSize(static_cast<int>(state.textCols * m_fontWidth), static_cast<int>(state.textRows * m_fontHeight));
        }
    }

    void GraphicsContext::PrintString(const char *text, bool newline) {
        if (!text || Error::IsPending()) {
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        const bool controlChrOff = Console::ControlChrOff();
        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (!controlChrOff && ch == '\n') {
                state.cursorCol = 1;
                state.cursorRow++;
                if (state.cursorRow > state.textRows) {
                    ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                    state.cursorRow = state.textRows;
                }
            } else if (!controlChrOff && ch == '\r') {
                continue;
            } else {
                if (state.cursorRow > state.textRows) {
                    ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                    state.cursorRow = state.textRows;
                }
                if (state.cursorCol > state.textCols) {
                    state.cursorCol = 1;
                    state.cursorRow++;
                    if (state.cursorRow > state.textRows) {
                        ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                        state.cursorRow = state.textRows;
                    }
                }

                const int64_t index = (state.cursorRow - 1) * state.textCols + (state.cursorCol - 1);
                state.textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, state.textFg, state.textBg};
                state.cursorCol++;
            }
        }

        if (newline) {
            state.cursorCol = 1;
            state.cursorRow++;
            if (state.cursorRow > state.textRows) {
                ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                state.cursorRow = state.textRows;
            }
        }

        state.textDirty = true;
    }

    void GraphicsContext::PrintStringAt(int64_t col, int64_t row, const char *text) {
        if (!text || Error::IsPending()) {
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        int64_t currentRow = row;
        int64_t currentCol = col;

        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (ch == '\n') {
                currentRow++;
                currentCol = col;
                continue;
            }
            if (ch == '\r') {
                continue;
            }
            if (currentRow < 1 || currentRow > state.textRows || currentCol < 1 || currentCol > state.textCols) {
                currentCol++;
                continue;
            }

            const int64_t index = (currentRow - 1) * state.textCols + (currentCol - 1);
            state.textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, state.textFg, state.textBg};
            currentCol++;
        }

        state.textDirty = true;
    }

    void GraphicsContext::Cls(uint32_t color, int32_t method) {
        (void)method;
        if (Error::IsPending()) {
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode == 0) {
            std::lock_guard<std::mutex> lock(m_textMutex);
            state.textBuffer.assign(static_cast<std::size_t>(state.textCols * state.textRows), TextCell{' ', state.textFg, state.textBg});
            state.cursorCol = 1;
            state.cursorRow = 1;
            state.textDirty = true;
        } else {
            Image &img = GetImage(m_writeHandle);
            if (img.data != nullptr) {
                if (IsPalettedMode(state.mode)) {
                    const uint8_t index = ResolveColorIndex(color, state.palette);
                    std::memset(img.data, index, static_cast<std::size_t>(QBX::GetPixelDataSize(img.width, img.height, img.format)));
                } else if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    const std::size_t pixelCount = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
                    const uint32_t fillColor = BgraColorToValue(GetQbcColor(color));
                    std::fill(static_cast<uint32_t *>(img.data), static_cast<uint32_t *>(img.data) + pixelCount, fillColor);
                }
            }
        }
    }

    uint32_t GraphicsContext::BackgroundColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const ImageState &state = GetImageState(target);
        return state.backgroundColor;
    }

    uint32_t GraphicsContext::ForegroundColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle < 0) ? m_writeHandle : handle;
        const ImageState &state = GetImageState(target);
        return state.foregroundColor;
    }

    int64_t GraphicsContext::CursorCol() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.cursorCol;
    }

    int64_t GraphicsContext::CursorRow() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.cursorRow;
    }

    int64_t GraphicsContext::FontWidth() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.fontWidth;
    }

    int64_t GraphicsContext::FontHeight() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.fontHeight;
    }

    void GraphicsContext::FreeImage(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index <= 1 || index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0 && m_imageModes[index] != 33)) {
            return;
        }
        if (m_imageConsole[index] != 0 || m_imageStates[index].isScreenPage) {
            return;
        }
        if (m_images[index].data != nullptr) {
            FreeImageData(m_images[index]);
        }
        if (index < m_palettedPresentImages.size() && m_palettedPresentImages[index].data != nullptr) {
            FreeImageData(m_palettedPresentImages[index]);
        }
        if (index < m_textures.size() && m_textures[index].id != 0) {
            const uint32_t texId = m_textures[index].id;
            MainLoop::RunOnMainThread([texId]() { Renderer::UnloadTexture(texId); });
        }
        if (index < m_renderTextures.size() && m_renderTextures[index].id != 0) {
            const RenderTexture2D rt = m_renderTextures[index];
            MainLoop::RunOnMainThread([rt]() { Renderer::UnloadRenderTexture({rt.id, rt.texture.id, rt.texture.width, rt.texture.height}); });
            m_renderTextures[index] = RenderTexture2D{};
        }
        ReleaseImageSlot(index);
    }

    int64_t GraphicsContext::NewImage(int64_t w, int64_t h, int32_t bpp) {
        if (w <= 0 || h <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        // _NEWIMAGE with a bpp of 0 creates a text-mode surface.
        if (bpp == 0) {
            const std::size_t index = CreateTextSurface(w, h);
            return ImageHandleFromIndex(index);
        }

        const std::size_t index = AcquireImageSlot();
        const int32_t mode = bpp;

        Image img;
        if (GraphicsContext::IsPalettedMode(mode)) {
            // Paletted modes store one byte per pixel (palette index).
            img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, 0);
        } else {
            img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);
        }

        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = static_cast<int64_t>(mode);

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = mode;
        state.width = w;
        state.height = h;
        state.palette = GraphicsContext::DefaultPalette(mode);
        state.blendEnabled = (mode == 32 || mode == 33);

        // _NEWIMAGE with a bpp of 33 creates a hardware-accelerated surface.
        if (mode == 33) {
            if (m_renderTextures.size() <= index) {
                m_renderTextures.resize(m_images.size());
            }
            m_renderTextures[index] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
        }

        return ImageHandleFromIndex(index);
    }

    int64_t GraphicsContext::NewImageFromRaylib(Image img, int64_t mode) {
        const std::size_t index = AcquireImageSlot();
        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = mode;

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = mode;
        state.width = img.width;
        state.height = img.height;

        // _LOADIMAGE with mode 33 creates a hardware-accelerated surface.
        if (mode == 33) {
            if (m_renderTextures.size() <= index) {
                m_renderTextures.resize(m_images.size());
            }
            m_renderTextures[index] = RenderTexture2D{};
            m_renderTextures[index] = MainLoop::RunOnMainThread([w = img.width, h = img.height]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(w, h);
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
            UploadImageToRenderTexture(ImageHandleFromIndex(index));
        }

        return ImageHandleFromIndex(index);
    }

    void GraphicsContext::EnsureHardwareLayerSize(int64_t handle, int64_t w, int64_t h) {
        if (w <= 0 || h <= 0) {
            return;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || m_imageModes[index] != 33) {
            return;
        }
        if (m_images[index].data != nullptr && m_images[index].width == w && m_images[index].height == h) {
            if (m_renderTextures[index].id != 0 && m_renderTextures[index].texture.width == w && m_renderTextures[index].texture.height == h) {
                return;
            }
        }

        if (m_images[index].data != nullptr) {
            FreeImageData(m_images[index]);
        }
        if (index < m_renderTextures.size() && m_renderTextures[index].id != 0) {
            const RenderTexture2D oldRt = m_renderTextures[index];
            MainLoop::RunOnMainThread([oldRt]() { Renderer::UnloadRenderTexture({oldRt.id, oldRt.texture.id, oldRt.texture.width, oldRt.texture.height}); });
            m_renderTextures[index] = RenderTexture2D{};
        }

        Image img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);
        m_images[index] = img;

        if (m_renderTextures.size() <= index) {
            m_renderTextures.resize(m_images.size());
        }
        m_renderTextures[index] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
            Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
            Renderer::BeginTextureMode(rt);
            Renderer::Clear(ColorTransparent);
            Renderer::EndTextureMode();
            return ToRenderTexture2D(rt);
        });

        ImageState &state = m_imageStates[index];
        state.width = w;
        state.height = h;
    }

    void GraphicsContext::UploadImageToRenderTexture(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || m_imageModes[index] != 33) {
            return;
        }
        if (m_renderTextures.size() <= index) {
            m_renderTextures.resize(m_images.size());
        }
        if (m_renderTextures[index].id == 0 || m_images[index].data == nullptr) {
            return;
        }
        MainLoop::RunOnMainThread([this, index]() {
            if (index < m_renderTextures.size() && m_renderTextures[index].id != 0 && m_images[index].data != nullptr) {
                const Image &img = m_images[index];
                Renderer::UpdateTexture(m_renderTextures[index].texture.id, 0, 0, img.width, img.height, img.data, img.format);
            }
        });
    }

    int64_t GraphicsContext::CopyImage(int64_t sourceHandle, int32_t mode) {
        if (mode != 32 && mode != 33) {
            mode = 32;
        }

        // Handle the special "copy from the last hardware surface" handle.
        if (sourceHandle == 1) {
            if (m_hardwareLayerHandle != 0) {
                sourceHandle = m_hardwareLayerHandle;
            } else {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
        }

        if (sourceHandle == 0) {
            sourceHandle = m_writeHandle;
        }

        if (sourceHandle == 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        const std::size_t srcIndex = ImageHandleToIndex(sourceHandle);
        if (srcIndex >= m_images.size() || (m_images[srcIndex].data == nullptr && m_imageModes[srcIndex] != 0 && m_imageModes[srcIndex] != 33)) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }

        int64_t w = GetWidth(sourceHandle);
        int64_t h = GetHeight(sourceHandle);
        if (w <= 0 || h <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        const std::size_t dstIndex = AcquireImageSlot();
        m_imageModes[dstIndex] = static_cast<int64_t>(mode);
        m_imageStates[dstIndex] = ImageState{};
        m_imageStates[dstIndex].mode = mode;
        m_imageStates[dstIndex].width = w;
        m_imageStates[dstIndex].height = h;

        Image img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);

        if (m_images[srcIndex].data != nullptr && m_images[srcIndex].width == img.width && m_images[srcIndex].height == img.height) {
            const Image &src = m_images[srcIndex];
            const ImageState &srcState = m_imageStates[srcIndex];
            const std::size_t count = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
            if (src.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
                uint8_t *dstPixels = static_cast<uint8_t *>(img.data);
                for (std::size_t i = 0; i < count; ++i) {
                    const uint8_t idx = srcPixels[i];
                    const uint32_t color = (idx < srcState.palette.size()) ? srcState.palette[idx] : PackColor(idx, idx, idx);
                    *reinterpret_cast<uint32_t *>(dstPixels + i * 4) = color;
                }
            } else {
                const std::size_t size = count * 4;
                std::memcpy(img.data, src.data, size);
            }
        }

        m_images[dstIndex] = img;
        m_textures[dstIndex] = Texture2D{};
        if (m_renderTextures.size() <= dstIndex) {
            m_renderTextures.resize(m_images.size());
        }
        m_renderTextures[dstIndex] = RenderTexture2D{};

        if (mode == 33) {
            m_renderTextures[dstIndex] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
            UploadImageToRenderTexture(ImageHandleFromIndex(dstIndex));
        }

        return ImageHandleFromIndex(dstIndex);
    }

    void GraphicsContext::CopyImagePixels(std::size_t srcIndex, std::size_t dstIndex) {
        if (srcIndex >= m_images.size() || dstIndex >= m_images.size()) {
            return;
        }
        if (m_images[srcIndex].data == nullptr || m_images[dstIndex].data == nullptr) {
            return;
        }
        const Image &src = m_images[srcIndex];
        Image &dst = m_images[dstIndex];
        const std::size_t size = static_cast<std::size_t>(QBX::GetPixelDataSize(src.width, src.height, src.format));
        if (size > 0) {
            std::memcpy(dst.data, src.data, size);
        }
        m_imageStates[dstIndex].textDirty = true;
        if (dstIndex < m_textures.size() && m_textures[dstIndex].id != 0) {
            MainLoop::RunOnMainThread([this, dstIndex]() {
                if (dstIndex < m_textures.size() && m_textures[dstIndex].id != 0 && m_images[dstIndex].data != nullptr) {
                    const Image &img = m_images[dstIndex];
                    Renderer::UpdateTexture(m_textures[dstIndex].id, 0, 0, img.width, img.height, img.data, img.format);
                }
            });
        }
    }

    void GraphicsContext::CopyTextCells(std::size_t srcIndex, std::size_t dstIndex) {
        if (srcIndex >= m_imageStates.size() || dstIndex >= m_imageStates.size()) {
            return;
        }
        const ImageState &src = m_imageStates[srcIndex];
        ImageState &dst = m_imageStates[dstIndex];
        dst.textBuffer = src.textBuffer;
        dst.textCols = src.textCols;
        dst.textRows = src.textRows;
        dst.fontWidth = src.fontWidth;
        dst.fontHeight = src.fontHeight;
        dst.cursorCol = src.cursorCol;
        dst.cursorRow = src.cursorRow;
        dst.textFg = src.textFg;
        dst.textBg = src.textBg;
        dst.blinkEnabled = src.blinkEnabled;
        UpdateTextColors(dst);
        dst.textDirty = true;
    }

} // namespace QBX

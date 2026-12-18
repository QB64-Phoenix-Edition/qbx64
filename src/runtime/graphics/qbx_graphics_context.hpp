#pragma once

#include "qbx_color.hpp"
#include "string/qbx_string.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace QBX {

    enum class DisplayLayer : int32_t {
        Software = 0,
        Hardware = 1,
        GlRender = 2,
        Hardware1 = 3,
    };

    enum class GlRenderMode : int32_t {
        Behind = 0,
        OnTop = 1,
        Only = 2,
    };

    struct TextCell {
        uint16_t value = 0;

        TextCell() = default;

        TextCell(uint8_t ch, uint8_t fg, uint8_t bg) {
            value = static_cast<uint16_t>(ch) | (static_cast<uint16_t>(PackAttr(fg, bg)) << 8);
        }

        uint8_t ch() const {
            return static_cast<uint8_t>(value & 0xFFu);
        }

        uint8_t attr() const {
            return static_cast<uint8_t>(value >> 8);
        }

        uint8_t fg() const {
            return attr() & 0x0Fu;
        }

        uint8_t bg() const {
            return attr() >> 4;
        }

        void setCh(uint8_t c) {
            value = (value & 0xFF00u) | static_cast<uint16_t>(c);
        }

        void setFg(uint8_t fg) {
            value = (value & 0xF0FFu) | (static_cast<uint16_t>(fg & 0x0Fu) << 8);
        }

        void setBg(uint8_t bg) {
            value = (value & 0x0FFFu) | (static_cast<uint16_t>(bg & 0x0Fu) << 12);
        }

      private:
        static uint8_t PackAttr(uint8_t fg, uint8_t bg) {
            return static_cast<uint8_t>((bg & 0x0Fu) << 4 | (fg & 0x0Fu));
        }
    };

    class GraphicsContext {
      public:
        struct FontData;
        static GraphicsContext &Instance();

        enum class DepthBufferMode : int8_t {
            Off = 0,
            On = 1,
            Locked = 2,
        };

        enum class ClearMethod : int32_t {
            EntirePage = 0,
            GraphicsViewport = 1,
            TextViewport = 2,
            ActiveViewport,
        };

        struct DepthBufferInfo {
            float *data = nullptr;
            int32_t width = 0;
            int32_t height = 0;
            DepthBufferMode mode = DepthBufferMode::Off;
        };

        struct ImageState {
            int64_t mode = 32;
            int64_t width = 0;
            int64_t height = 0;
            int64_t textCols = 0;
            int64_t textRows = 0;
            int64_t fontWidth = 8;
            int64_t fontHeight = 16;
            int64_t cursorCol = 1;
            int64_t cursorRow = 1;
            int64_t fontHandle = 16;
            int64_t printMode = 3;
            uint8_t textFg = 7;
            uint8_t textBg = 0;
            uint32_t backgroundColor = ColorBlack;
            uint32_t foregroundColor = 0xFFFFFFFF;
            std::vector<uint32_t> palette;
            std::optional<uint32_t> clearColor;
            bool cursorVisible = false;
            bool textDirty = true;
            bool isConsole = false;
            bool isScreenPage = false;
            bool blendEnabled = true;
            bool blinkEnabled = true;
            DepthBufferMode depthBufferMode = DepthBufferMode::On;
            std::optional<std::vector<float>> depthBuffer;
            std::vector<TextCell> textBuffer;

            // WINDOW / VIEW coordinate transformation state.
            bool hasWindow = false;
            bool hasView = false;
            bool viewScreen = false;
            bool windowScreen = false;
            float windowX1 = 0.0f;
            float windowY1 = 0.0f;
            float windowX2 = 0.0f;
            float windowY2 = 0.0f;
            int32_t viewMinX = 0;
            int32_t viewMinY = 0;
            int32_t viewMaxX = 0;
            int32_t viewMaxY = 0;

            // VIEW PRINT text viewport.
            bool hasViewPrint = false;
            int64_t viewPrintTop = 1;
            int64_t viewPrintBottom = 0;
        };

        // Core lifecycle
        void Init();
        void Cleanup();
        bool IsActive() const;
        void SetActive(bool active);

        // Window/config state
        bool IsInitiallyHidden() const;
        void SetInitiallyHidden(bool value);
        bool IsSuppressAutoCreate() const;
        void SetSuppressAutoCreate(bool value);
        bool IsResizable() const;
        void SetResizable(bool value);
        int32_t GetResizeMode() const;
        void SetResizeMode(int32_t mode);
        const std::string &GetTitle() const;
        void SetTitle(std::string title);
        int64_t GetIcon() const;
        void SetIcon(int64_t icon);
        void RegisterDefaultIcon(const uint8_t *data, std::size_t size);
        bool HasDefaultIcon() const;
        bool ApplyDefaultIcon();

        // File drop state
        void AcceptFileDrop(bool enabled);
        void PollFileDrops();
        int64_t TotalDroppedFiles() const;
        std::string DroppedFile(int64_t index) const;
        void FinishDrop();

        // Image storage
        std::size_t AcquireImageSlot();
        void ReleaseImageSlot(std::size_t index);
        Image &GetImage(int64_t handle);
        Texture2D &GetTexture(int64_t handle);
        ImageState &GetImageState(int64_t handle);
        const ImageState &GetImageState(int64_t handle) const;
        int64_t GetMode(int64_t handle) const;
        void SetMode(int64_t handle, int64_t mode);

        // WINDOW / VIEW coordinate transforms
        void Window(int64_t handle, bool screen, float x1, float y1, float x2, float y2);
        void ResetWindow(int64_t handle);
        void View(int64_t handle, bool screen, int32_t x1, int32_t y1, int32_t x2, int32_t y2, std::optional<uint32_t> fill, std::optional<uint32_t> border);
        void ResetView(int64_t handle);
        void ViewPrint(int64_t handle, int64_t topLine, int64_t bottomLine);
        void ResetViewPrint(int64_t handle);
        [[nodiscard]] float PMap(int64_t handle, float coord, int32_t mode) const;

        // Image creation / destruction
        int64_t NewImage(int64_t w, int64_t h, int32_t bpp = 32);
        int64_t NewImageFromRenderer(Image img, int64_t mode);
        int64_t CopyImage(int64_t sourceHandle, int32_t mode);
        void FreeImage(int64_t handle);
        void PrintImage(int64_t handle);
        bool IsImageHandleValid(int64_t handle) const;
        bool IsHardwareImage(int64_t handle) const;

        // Hardware/GPU image access
        RenderTexture2D &GetRenderTexture(int64_t handle);
        void EnsureHardwareLayerSize(int64_t handle, int64_t w, int64_t h);
        void UploadImageToRenderTexture(int64_t handle);

        // Handle/page mapping
        int64_t ImageHandleFromIndex(std::size_t index) const;
        std::size_t ImageHandleToIndex(int64_t handle) const;
        std::size_t GetPageIndex(int64_t pageNumber);
        int64_t ResolveHandle(int64_t handle);

        // Console image
        int64_t InitializeConsoleImage();
        int64_t ConsoleImageHandle() const;
        bool IsConsoleImage(int64_t handle) const;
        int64_t HardwareLayerHandle();
        int64_t Hardware1LayerHandle();

        // Screen pages
        int64_t GetScreenMode() const;
        void Screen(std::optional<int32_t> mode = std::nullopt, std::optional<int32_t> activePage = std::nullopt,
                    std::optional<int32_t> visualPage = std::nullopt);
        void PCopy(int64_t src, int64_t dst);

        void Dest(int64_t handle);
        void Source(int64_t handle);
        int64_t GetDest() const;
        int64_t GetSource() const;

        int64_t GetDisplayHandle() const;
        void SetDisplayHandle(int64_t handle);

        // Blend state (per-image, default enabled for 32-bit surfaces).
        void SetBlendEnabled(int64_t handle, bool enabled);
        bool GetBlendEnabled(int64_t handle);

        // Depth buffer state (per-image, default enabled for 3D _MAPTRIANGLE).
        void DepthBuffer(int32_t mode, int64_t handle);
        DepthBufferInfo GetDepthBuffer(int64_t handle);

        // Blink state (per-image text mode, default enabled).
        void SetBlinkEnabled(bool enabled);
        bool IsBlinkEnabled() const;

        // Internal storage accessors (used by GraphicsInternal compatibility layer).
        std::vector<Image> &Images();
        std::vector<int64_t> &ImageModes();
        std::vector<Texture2D> &Textures();
        std::vector<std::size_t> &FreeImageIndices();
        std::vector<uint8_t> &ImageConsole();
        std::vector<ImageState> &ImageStates();

        // Presentation
        void Present();
        bool AutoDisplay() const;
        void SetAutoDisplay(bool enabled);
        void SetDisplayOrder(const std::vector<int32_t> &layers);
        std::vector<int32_t> GetDisplayOrder() const;

        // Drawing surface queries
        int64_t GetWidth(int64_t handle);
        int64_t GetHeight(int64_t handle);
        int64_t GetPixelSize(int64_t handle);
        bool IsTextMode(int64_t handle) const;
        static bool IsPalettedMode(int64_t mode);
        static int32_t GetModePixelSize(int64_t mode);
        static int32_t GetPaletteSize(int64_t mode);

        // Palette operations
        void PaletteColor(int32_t attribute, uint32_t newColor, int64_t handle = -1);
        uint32_t PaletteColor(int32_t attribute, int64_t handle) const;
        void ResetPalette(int64_t handle = -1);
        void PaletteUsing(const void *data, size_t elementSize, bool isSigned, int64_t availableCount, int64_t count = -1, int64_t handle = -1);
        void ClearColor(std::optional<uint32_t> color, int64_t handle = -1);
        int64_t ClearColor(int64_t handle = -1) const;
        bool HasClearColor(int64_t handle = -1) const;
        void SetAlpha(uint8_t alpha, std::optional<uint32_t> color1, std::optional<uint32_t> color2, int64_t handle = -1);
        uint32_t DefaultColor(int64_t handle = -1) const;
        void CopyPalette(int64_t sourceHandle, int64_t destHandle);
        static std::vector<uint32_t> DefaultPalette(int64_t mode);

        // Graphics cursor (last PSET / LINE end point)
        float GetDrawCursorX() const;
        float GetDrawCursorY() const;
        void SetDrawCursor(float x, float y);

        // Text mode operations
        void Width(int64_t cols, int64_t rows);
        void Locate(int64_t row, int64_t col, int32_t visible = -1);
        void SetColor(int32_t fg, int32_t bg, int32_t border = -1);
        int64_t RendererFont(std::optional<int64_t> imageHandle = std::nullopt) const;
        void RendererFont(int64_t fontHandle, std::optional<int64_t> imageHandle = std::nullopt);
        int64_t PrintMode(std::optional<int64_t> imageHandle = std::nullopt) const;
        void PrintMode(int64_t mode, std::optional<int64_t> imageHandle = std::nullopt);
        void PrintString(const char *text, bool newline = false);
        void PrintStringAt(int64_t col, int64_t row, const char *text, int64_t imageHandle = -1);
        void UPrintStringAt(int64_t col, int64_t row, const char *text, int32_t utfEncoding = 0, int64_t fontHandle = -1, int64_t imageHandle = -1);
        void Cls(uint32_t color = 0, int32_t method = 0);
        std::optional<int64_t> Cls(int64_t handle, ClearMethod method, std::optional<uint32_t> color);
        uint32_t BackgroundColor(int64_t handle = -1) const;
        uint32_t ForegroundColor(int64_t handle = -1) const;

        int64_t CursorCol() const;
        int64_t CursorRow() const;
        int64_t FontWidth(int64_t fontHandle = -1);
        int64_t FontHeight(int64_t fontHandle = -1);
        int64_t UFontHeight(int64_t fontHandle = -1);
        int64_t ULineSpacing(int64_t fontHandle = -1);
        int64_t PrintWidth(const char *text, int64_t imageHandle = -1);
        int64_t UPrintWidth(const char *text, int32_t utfEncoding = 0, int64_t fontHandle = -1);
        int64_t UCharPos(const char *text, void *outArray = nullptr, int64_t outArraySize = 0, int32_t encoding = 0, int64_t fontHandle = -1);

        int64_t LoadFont(const DString &source, int64_t size, const char *style);
        void FreeFont(int64_t handle);

        Image RenderTextSurface(int64_t handle, int32_t &outW, int32_t &outH);
        const FontData *GetFontData(int64_t fontHandle);
        void EnsureBuiltinFontsLoaded();
        void EnsureFontTexture(FontData &fd);

        std::mutex &TextMutex();

      private:
        GraphicsContext() = default;
        ~GraphicsContext() = default;
        GraphicsContext(const GraphicsContext &) = delete;
        GraphicsContext &operator=(const GraphicsContext &) = delete;

        void FreeScreenPages();
        void CreateScreenPagesForMode(int32_t mode);
        std::size_t CreateTextSurface(int64_t cols, int64_t rows);
        void CreateTextSurfaceAt(std::size_t index, int64_t cols, int64_t rows);
        void EnsureDefaultScreenPage();
        void EnsureImageSlot(std::size_t index);
        void CopyImagePixels(std::size_t srcIndex, std::size_t dstIndex);
        void CopyTextCells(std::size_t srcIndex, std::size_t dstIndex);
        int64_t GetTextRowCount(const ImageState &state);

        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        void InitializeHardwareLayers();
        Color GetTextColor(uint32_t attr, const ImageState &state) const;
        void CreateBuiltinFont(FontData &bf, int32_t charHeight, const unsigned char *data, int32_t horizScale = 1);
        bool BuildFontFromTtf(FontData &bf, std::vector<uint8_t> data, int64_t size, const char *style);
        bool StyleContains(const char *style, std::string_view option) const;
        void UpdatePalettedTexture(std::size_t index);

        std::vector<Image> m_images;
        std::vector<Image> m_palettedPresentImages;
        std::vector<int64_t> m_imageModes;
        std::vector<Texture2D> m_textures;
        std::vector<RenderTexture2D> m_renderTextures;
        std::vector<std::size_t> m_freeImageIndices;
        std::vector<uint8_t> m_imageConsole;
        std::vector<ImageState> m_imageStates;
        std::vector<int64_t> m_pages;

        int64_t m_writeHandle = 0;
        int64_t m_readHandle = 0;
        int64_t m_displayHandle = 0;
        int64_t m_hardwareLayerHandle = 0;
        int64_t m_hardware1LayerHandle = 0;
        int64_t m_consoleImageHandle = 0;
        std::size_t m_consoleImageIndex = 0;

        int64_t m_screenMode = -1;
        bool m_keepPage0 = false;

        bool m_initiallyHidden = false;
        std::atomic<bool> m_suppressAutoCreate{false};
        bool m_resizable = true;
        std::atomic<int32_t> m_resizeMode{0};
        int64_t m_icon = 0;
        std::vector<uint8_t> m_defaultIconBytes;
        std::string m_title;

        std::atomic<bool> m_active{false};
        bool m_rendererInitialized = false;
        int64_t m_fontWidth = 8;
        int64_t m_fontHeight = 16;
        float m_drawCursorX = 0.0f;
        float m_drawCursorY = 0.0f;
        std::mutex m_textMutex;

        std::atomic<bool> m_autoDisplay{true};

        std::vector<int32_t> m_displayOrder = {0, 1, 2, 3}; // _SOFTWARE, _HARDWARE, _GLRENDER, _HARDWARE1
        mutable std::mutex m_displayOrderMutex;

        std::atomic<bool> m_acceptFileDrop{false};
        std::vector<std::string> m_droppedFiles;
        mutable std::mutex m_dropMutex;

      public:
        struct CachedGlyph {
            float advanceX = 0.0f;
            int32_t offsetX = 0;
            int32_t offsetY = 0;
            int32_t width = 0;
            int32_t height = 0;
            std::vector<uint8_t> bitmap;
        };

        struct FontData {
            ::RendererFont font{};
            Image atlas;
            std::unique_ptr<GlyphInfo[]> glyphStorage;
            std::unique_ptr<Rectangle[]> recStorage;
            std::vector<uint8_t> ttfData;
            mutable std::unordered_map<char32_t, CachedGlyph> unicodeGlyphs;
            mutable std::mutex unicodeMutex;
            int32_t baseSize = 0;    // requested FONTHEIGHT
            int32_t uFontHeight = 0; // UFONTHEIGHT (ascender+descender+line gap)
            int32_t lineSpacing = 0; // ULINESPACING
            int32_t fontWidth = 0;   // 0 for proportional, else monospace cell width
            int32_t cellWidth = 0;   // max advance used for text mode grid
            int32_t charHeight = 0;  // same as baseSize
            int32_t ascent = 0;      // legacy baseline offset from cell top (pixels)
            int32_t uAscent = 0;     // Unicode ascender offset from cell top (pixels)
            int32_t glyphCount = 0;
            bool loaded = false;
            bool monospace = false;
        };

      private:
        FontData m_font8;
        FontData m_font9;
        FontData m_font14;
        FontData m_font15;
        FontData m_font16;
        FontData m_font17;
        std::unordered_map<int64_t, std::unique_ptr<FontData>> m_loadedFonts;
        int64_t m_nextFontHandle = 256;
    };

} // namespace QBX

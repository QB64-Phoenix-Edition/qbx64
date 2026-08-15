#pragma once

#include "qbx_color.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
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
        uint8_t ch = ' ';
        uint8_t fg = 7;
        uint8_t bg = 0;
    };

    class GraphicsContext {
      public:
        static GraphicsContext &Instance();

        enum class DepthBufferMode : int8_t {
            Off = 0,
            On = 1,
            Locked = 2,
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
            uint8_t textFg = 7;
            uint8_t textBg = 0;
            uint32_t backgroundColor = 0;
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
        const std::string &GetTitle() const;
        void SetTitle(std::string title);
        int64_t GetIcon() const;
        void SetIcon(int64_t icon);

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

        // Image creation / destruction
        int64_t NewImage(int64_t w, int64_t h, int32_t bpp = 32);
        int64_t NewImageFromRaylib(Image img, int64_t mode);
        int64_t CopyImage(int64_t sourceHandle, int32_t mode);
        void FreeImage(int64_t handle);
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
        int64_t HardwareLayerHandle() const;
        int64_t Hardware1LayerHandle() const;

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
        void ClearColor(std::optional<uint32_t> color, int64_t handle = -1);
        int64_t ClearColor(int64_t handle = -1) const;
        bool HasClearColor(int64_t handle = -1) const;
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
        void Font(int64_t fontHeight);
        void PrintString(const char *text, bool newline = false);
        void PrintStringAt(int64_t col, int64_t row, const char *text);
        void Cls(uint32_t color = 0, int32_t method = 0);
        uint32_t BackgroundColor(int64_t handle = -1) const;
        uint32_t ForegroundColor(int64_t handle = -1) const;

        int64_t CursorCol() const;
        int64_t CursorRow() const;
        int64_t FontWidth() const;
        int64_t FontHeight() const;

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

        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        void InitializeHardwareLayers();
        const ::Font &GetFont(int64_t fontHeight) const;
        Color GetTextColor(uint32_t attr, const ImageState &state) const;
        struct BuiltinFont;
        void CreateBuiltinFont(BuiltinFont &bf, int32_t charHeight, const unsigned char *data);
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
        int64_t m_icon = 0;
        std::string m_title;

        std::atomic<bool> m_active{false};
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

        struct BuiltinFont {
            ::Font font{};
            std::unique_ptr<GlyphInfo[]> glyphStorage;
            std::unique_ptr<Rectangle[]> recStorage;
            int32_t charHeight = 0;
            bool loaded = false;
        };

        BuiltinFont m_font8;
        BuiltinFont m_font16;
    };

} // namespace QBX

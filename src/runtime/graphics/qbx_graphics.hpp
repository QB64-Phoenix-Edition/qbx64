#pragma once

#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace QBX {

    // Forward declaration; the definition lives in qbx_graphics_context.hpp.
    struct TextCell;

    class Graphics {
      public:
        // Core Graphics
        static void Screen(std::optional<int32_t> mode = std::nullopt, std::optional<int32_t> activePage = std::nullopt,
                           std::optional<int32_t> visualPage = std::nullopt);
        static int64_t NewImage(int64_t w, int64_t h, int32_t bpp = 32);
        static int64_t CopyImage(int64_t sourceHandle, int32_t mode = 32);
        static void FreeImage(int64_t handle);
        static void PrintImage(int64_t handle = 0);
        static void SaveImage(const DString &filename, int64_t imageHandle = -2147483648LL, const DString &requirements = DString());
        static void Dest(int64_t handle);
        static void Source(int64_t handle);
        static int64_t GetDest();
        static int64_t GetSource();
        static int64_t GetDisplayHandle();

        // Console image handle: created at startup when a console is active.
        static int64_t ConsoleImageHandle();
        static bool IsConsoleImage(int64_t handle);
        static int64_t InitializeConsoleImage();

        // Drawing
        static void Draw(const DString &command);
        static void Cls(uint32_t color = 0, int32_t method = 0);
        static uint32_t BackgroundColor(int64_t handle = -1);
        static uint32_t ForegroundColor(int64_t handle = -1);
        static void PaletteColor(int32_t attribute, uint32_t newColor, int64_t handle = -1);
        static uint32_t PaletteColor(int32_t attribute, int64_t handle = -1);
        static void ResetPalette(int64_t handle = -1);
        static void PaletteUsingRaw(const void *data, size_t elementSize, bool isSigned, int64_t availableCount, int64_t count = -1, int64_t handle = -1);

        template <typename ArrayT>
        static void PaletteUsing(const ArrayT &arr, int64_t startIndex, int64_t lowerBound, int64_t count = -1, int64_t handle = -1) {
            int64_t offset = startIndex - lowerBound;
            if (offset < 0) {
                offset = 0;
            }
            const int64_t totalSize = static_cast<int64_t>(arr.size());
            if (offset >= totalSize) {
                return;
            }
            using ElemT = std::decay_t<decltype(*arr.data())>;
            PaletteUsingRaw(arr.data() + offset, sizeof(ElemT), std::is_signed_v<ElemT>, totalSize - offset, count, handle);
        }

        static void ClearColor(std::optional<uint32_t> color = std::nullopt, int64_t handle = -1);
        static int64_t ClearColor(int64_t handle = -1);
        static void SetAlpha(uint8_t alpha, std::optional<uint32_t> color1 = std::nullopt, std::optional<uint32_t> color2 = std::nullopt, int64_t handle = -1);
        static uint32_t DefaultColor(int64_t handle = -1);
        static void CopyPalette(int64_t sourceHandle, int64_t destHandle);
        static void PSet(float x, float y, std::optional<uint32_t> color = std::nullopt, bool isPreset = false);
        static void Line(float x1, float y1, float x2, float y2, std::optional<uint32_t> color = std::nullopt, int32_t style = 0, uint32_t pattern = 0,
                         int32_t flags = 0);
        static void Circle(double x, double y, double r, std::optional<uint32_t> color = std::nullopt, std::optional<double> start = std::nullopt,
                           std::optional<double> end = std::nullopt, std::optional<double> aspect = std::nullopt, int32_t flags = 0);
        static void Paint(float x, float y, std::optional<uint32_t> fillColor = std::nullopt, std::optional<uint32_t> borderColor = std::nullopt);
        static void Paint(float x, float y, const DString &tile, std::optional<uint32_t> borderColor = std::nullopt);
        static void MapTriangle(int64_t sourceHandle, float sx1, float sy1, float sx2, float sy2, float sx3, float sy3, int64_t destHandle, bool is3D,
                                float dx1, float dy1, float dz1, float dx2, float dy2, float dz2, float dx3, float dy3, float dz3, uint32_t flags);
        static void DepthBuffer(int32_t mode, int64_t handle = 0);
        static void PrintText(const char *text, int64_t x, int64_t y, uint32_t color = 0xFFFFFFFF);
        static void Present();
        static QBBool AutoDisplay();
        static void SetAutoDisplay(bool enabled);
        static void DisplayOrder(int32_t a = -1, int32_t b = -1, int32_t c = -1, int32_t d = -1);
        static void GlRender(int32_t mode);
        static void PCopy(int64_t src, int64_t dst);

        // Text mode
        static void Width(int64_t cols, int64_t rows);
        static void Locate(int64_t row, int64_t col, int32_t visible = -1);
        static void SetColor(int32_t fg = -1, int32_t bg = -1, int32_t border = -1);
        static int64_t GetFont(int64_t imageHandle = -2147483648LL);
        static void SetFont(int64_t fontHandle, int64_t imageHandle = -2147483648LL);
        static int64_t RendererFont(int64_t imageHandle = -2147483648LL);
        static void RendererFont(int64_t fontHandle, int64_t imageHandle);
        static int64_t GetPrintMode(int64_t imageHandle = -2147483648LL);
        static void SetPrintMode(int64_t mode, int64_t imageHandle = -2147483648LL);
        static int64_t PrintMode(int64_t imageHandle = -2147483648LL);
        static void PrintMode(int64_t mode, int64_t imageHandle = -2147483648LL);
        static void PrintString(const char *text, bool newline = false);
        static void PrintStringAt(int64_t col, int64_t row, const char *text, int64_t imageHandle = -1);
        static void UPrintStringAt(int64_t col, int64_t row, const char *text, int32_t utfEncoding = 0, int64_t fontHandle = -1, int64_t imageHandle = -1);
        static int64_t CursorCol();
        static int64_t CursorRow();
        static int64_t FontWidth(int64_t fontHandle = -1);
        static int64_t FontHeight(int64_t fontHandle = -1);
        static int64_t UFontHeight(int64_t fontHandle = -1);
        static int64_t ULineSpacing(int64_t fontHandle = -1);
        static bool IsTextMode(int64_t handle = -1);

        static void ShowWindow();
        static void HideWindow();
        static void SetResizable(bool enabled);
        static int32_t GetResizeMode();
        static void SetResizeMode(int32_t mode);
        static void SetInitiallyHidden(bool hidden);
        static void SetSuppressAutoCreate(bool suppress);
        static void EnsureInit();

        // Window / screen state helpers
        static QBBool ScreenExists();
        static int64_t ScreenX();
        static int64_t ScreenY();
        static intptr_t WindowHandle(int32_t handleType = 0);
        static int64_t DesktopWidth();
        static int64_t DesktopHeight();
        static int64_t DesktopRefreshRate();
        static QBBool WindowHasFocus();
        static QBBool ScreenIcon();
        static void MinimizeWindow();
        static void ScreenClick(int32_t x, int32_t y, std::optional<int32_t> button);
        static int64_t ScreenImage(std::optional<int32_t> x1 = std::nullopt, std::optional<int32_t> y1 = std::nullopt, std::optional<int32_t> x2 = std::nullopt,
                                   std::optional<int32_t> y2 = std::nullopt);
        static void ScreenMove(int32_t x, int32_t y);
        static void ScreenMoveMiddle();
        static void ScreenPrint(const DString &text);
        static DString Title();
        static void SetTitle(const DString &title);
        static void MouseHide(bool disable = false);
        static void MouseShow();
        static void MouseShow(std::optional<std::string_view> style);
        static void MouseCursor(int64_t imageHandle, int32_t hotspotX = 0, int32_t hotspotY = 0);
        static void WindowSizeLimit(bool hasMin, int32_t minW, int32_t minH, bool hasMax, int32_t maxW, int32_t maxH);
        static void SetFullscreen(int32_t mode = 0, int32_t smooth = 0);
        static void AllowFullscreen(int32_t mode = 3, int32_t smooth = 2);
        static void SetIcon(int64_t handle = -1, int64_t smallHandle = -1);
        static void RegisterDefaultIcon(const uint8_t *data, std::size_t size);

        // File drop support (Renderer/Windows).
        static void AcceptFileDrop(bool enabled);
        static void PollFileDrops();
        static int64_t TotalDroppedFiles();
        static DString DroppedFile(int64_t index);
        static void FinishDrop();

        static int64_t LoadImage(const DString &filename, int32_t mode = 32, const DString &requirements = DString());
        static int64_t LoadImage(const char *filename, int32_t mode = 32, const char *requirements = "");
        static int64_t LoadFont(const DString &source, int64_t size, const char *style = "");
        static void FreeFont(int64_t handle);
        static void MapUnicode(int64_t unicode, int64_t asciiCode);
        static int64_t GetMapUnicode(int64_t asciiCode);
        static uint32_t GetUnicodeForAscii(uint8_t ascii);
        static int64_t PrintWidth(const char *text, int64_t imageHandle = -1);
        static int64_t UPrintWidth(const char *text, int32_t utfEncoding = 0, int64_t fontHandle = -1);
        static int64_t UCharPos(const char *text, void *outArray = nullptr, int64_t outArraySize = 0, int32_t encoding = 0, int64_t fontHandle = -1);
        static void PutImage(int64_t sourceHandle, int64_t destHandle, float dx1, float dy1, float dx2, float dy2, float sx1, float sy1, float sx2, float sy2,
                             uint32_t flags);
        static void Get(float x1, float y1, float x2, float y2, void *buffer, int64_t bufferBytes);
        static void Put(float x, float y, const void *buffer, int64_t bufferBytes, int32_t action, bool clip, std::optional<uint32_t> omitColor = std::nullopt);
        static int64_t Point(int64_t x, int64_t y);
        static double PointCoord(int32_t mode);
        static float PMap(float coord, int32_t mode);
        static void Window(bool screen, float x1, float y1, float x2, float y2);
        static void Window();
        static void View(bool screen, int32_t x1, int32_t y1, int32_t x2, int32_t y2, std::optional<uint32_t> fill, std::optional<uint32_t> border);
        static void View();
        static void ViewPrint(int64_t topLine, int64_t bottomLine);
        static void ViewPrint();

        // Color
        static uint32_t RGB(int32_t r, int32_t g, int32_t b, int32_t a = 255, int64_t imageHandle = 0, bool force32 = false);
        static uint32_t RGBA(int32_t r, int32_t g, int32_t b, int32_t a, int64_t imageHandle = 0);
        static uint32_t HSB(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha = 255);
        static uint32_t HSBA(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha, int64_t imageHandle = 0);
        static int32_t Red(uint32_t color, int64_t imageHandle = 0);
        static int32_t Green(uint32_t color, int64_t imageHandle = 0);
        static int32_t Blue(uint32_t color, int64_t imageHandle = 0);
        static int32_t Alpha(uint32_t color, int64_t imageHandle = 0);
        static int32_t Hue(uint32_t color, int64_t imageHandle = 0);
        static int32_t Saturation(uint32_t color, int64_t imageHandle = 0);
        static int32_t Brightness(uint32_t color, int64_t imageHandle = 0);

        // State
        static int64_t GetWidth(int64_t handle = -1);
        static int64_t GetHeight(int64_t handle = -1);
        static int64_t GetPixelSize(int64_t handle = -1);
        static void Blend(int64_t handle = -1);
        static void DontBlend(int64_t handle = -1);
        static QBBool BlendEnabled(int64_t handle = -1);
        static void Blink(bool enabled = true);
        static QBBool BlinkEnabled();

        // Graphics cursor (last PSET / LINE end point)
        static float GetCursorX();
        static float GetCursorY();
        static void SetCursor(float x, float y);

        // Internal initialization
        static void Init();
        static void Cleanup();
        static bool IsActive();

        using TextCell = ::QBX::TextCell;

      private:
        // All state (active flag, dest/source handles, cursor, window config)
        // lives in GraphicsContext; Graphics is a pure facade.
    };

} // namespace QBX

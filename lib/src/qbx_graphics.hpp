#pragma once

#include "qbx_string.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace QBC {

    class Graphics {
      public:
        // Core Graphics
        static void Screen(int32_t mode);
        static int64_t NewImage(int64_t w, int64_t h, int32_t bpp = 32);
        static void FreeImage(int64_t handle);
        static void Dest(int64_t handle);
        static void Source(int64_t handle);
        static int64_t GetDest();
        static int64_t GetSource();

        // Drawing
        static void Cls(uint32_t color = 0, int32_t method = 0);
        static void PSet(float x, float y, uint32_t color, int32_t flags = 0);
        static void Line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style = 0, uint32_t pattern = 0, int32_t flags = 0);
        static void Circle(double x, double y, double r, uint32_t color, double start = 0, double end = 6.283185307179586, double aspect = 1.0,
                           int32_t flags = 0);
        static void Paint(float x, float y, uint32_t fillColor, uint32_t borderColor);
        static void Paint(float x, float y, const DString &tile, uint32_t borderColor);
        static void PrintText(const char *text, int64_t x, int64_t y, uint32_t color = 0xFFFFFFFF);
        static void Present();

        // Text mode
        static void Width(int64_t cols, int64_t rows);
        static void Locate(int64_t row, int64_t col, int32_t visible = -1);
        static void SetColor(int32_t fg = -1, int32_t bg = -1, int32_t border = -1);
        static void Font(int64_t fontHeight);
        static void PrintString(const char *text, bool newline = false);
        static void PrintStringAt(int64_t col, int64_t row, const char *text);
        static int64_t CursorCol();
        static int64_t CursorRow();
        static int64_t FontWidth();
        static int64_t FontHeight();
        static bool IsTextMode(int64_t handle = -1);

        static void ShowWindow();
        static void HideWindow();
        static void SetResizable(bool enabled);
        static void SetInitiallyHidden(bool hidden);
        static void SetSuppressAutoCreate(bool suppress);
        static void EnsureInit();

        // Window / screen state helpers
        static int64_t ScreenExists();
        static int64_t ScreenX();
        static int64_t ScreenY();
        static int64_t WindowHandle();
        static int64_t DesktopWidth();
        static int64_t DesktopHeight();
        static int64_t WindowHasFocus();
        static int64_t ScreenIcon();
        static DString Title();
        static void SetTitle(const DString &title);
        static void MouseHide();
        static void MouseShow();
        static void SetIcon(int64_t handle = -1);

        static int64_t LoadImage(const char *filename, int32_t mode = 32);
        static void PutImage(int64_t sourceHandle, int64_t destHandle);
        static int64_t Point(int64_t x, int64_t y);

        // Color
        static uint32_t RGB(int32_t r, int32_t g, int32_t b, int32_t a = 255);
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

        // Graphics cursor (last PSET / LINE end point)
        static float GetCursorX();
        static float GetCursorY();
        static void SetCursor(float x, float y);

        // Internal initialization
        static void Init();
        static void Cleanup();
        static bool IsActive();

        struct TextCell {
            uint8_t ch;
            uint8_t fg;
            uint8_t bg;
        };

      private:
        static std::atomic<bool> m_active;
        static int64_t m_destHandle;
        static bool m_destHandleSet;
        static int64_t m_sourceHandle;
        static bool m_sourceHandleSet;
        static float m_cursorX;
        static float m_cursorY;

        static int64_t m_textCols;
        static int64_t m_textRows;
        static int64_t m_fontWidth;
        static int64_t m_fontHeight;
        static int64_t m_cursorCol;
        static int64_t m_cursorRow;
        static bool m_cursorVisible;
        static uint8_t m_textFg;
        static uint8_t m_textBg;
        static std::vector<TextCell> m_textBuffer;
        static bool m_textDirty;
        static bool m_resizable;
        static bool m_initiallyHidden;
        static std::atomic<bool> m_suppressAutoCreate;
        static std::string m_title;
        static int64_t m_icon;
        static std::mutex m_textMutex;

        // Image/texture/render-target storage lives in qbx_graphics.cpp to avoid
        // leaking raylib types into this header.
    };

} // namespace QBC

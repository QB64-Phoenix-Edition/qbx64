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
        static int32_t NewImage(int32_t w, int32_t h, int32_t bpp = 32);
        static void FreeImage(int32_t handle);
        static void Dest(int32_t handle);
        static void Source(int32_t handle);
        static int32_t GetDest();
        static int32_t GetSource();

        // Drawing
        static void Cls(uint32_t color = 0, int32_t method = 0);
        static void PSet(float x, float y, uint32_t color, int32_t flags = 0);
        static void Line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style = 0, uint32_t pattern = 0, int32_t flags = 0);
        static void Circle(double x, double y, double r, uint32_t color, double start = 0, double end = 6.283185307179586, double aspect = 1.0,
                           int32_t flags = 0);
        static void Paint(float x, float y, uint32_t fillColor, uint32_t borderColor);
        static void Paint(float x, float y, const DString &tile, uint32_t borderColor);
        static void PrintText(const char *text, int32_t x, int32_t y, uint32_t color = 0xFFFFFFFF);
        static void Present();

        // Text mode
        static void Width(int32_t cols, int32_t rows);
        static void Locate(int32_t row, int32_t col, int32_t visible = -1);
        static void SetColor(int32_t fg = -1, int32_t bg = -1, int32_t border = -1);
        static void Font(int32_t fontHeight);
        static void PrintString(const char *text, bool newline = false);
        static void PrintStringAt(int32_t col, int32_t row, const char *text);
        static int32_t CursorCol();
        static int32_t CursorRow();
        static int32_t FontWidth();
        static int32_t FontHeight();
        static bool IsTextMode(int32_t handle = -1);

        static void ShowWindow();
        static void HideWindow();
        static void SetResizable(bool enabled);

        static int32_t LoadImage(const char *filename, int32_t mode = 32);
        static void PutImage(int32_t sourceHandle, int32_t destHandle);
        static int32_t Point(int32_t x, int32_t y);

        // Color
        static uint32_t RGB(int32_t r, int32_t g, int32_t b, int32_t a = 255);
        static uint32_t RGBA(int32_t r, int32_t g, int32_t b, int32_t a, int32_t imageHandle = 0);
        static uint32_t HSB(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha = 255);
        static uint32_t HSBA(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha, int32_t imageHandle = 0);
        static int32_t Red(uint32_t color, int32_t imageHandle = 0);
        static int32_t Green(uint32_t color, int32_t imageHandle = 0);
        static int32_t Blue(uint32_t color, int32_t imageHandle = 0);
        static int32_t Alpha(uint32_t color, int32_t imageHandle = 0);
        static int32_t Hue(uint32_t color, int32_t imageHandle = 0);
        static int32_t Saturation(uint32_t color, int32_t imageHandle = 0);
        static int32_t Brightness(uint32_t color, int32_t imageHandle = 0);

        // State
        static int32_t GetWidth(int32_t handle = -1);
        static int32_t GetHeight(int32_t handle = -1);
        static int32_t GetPixelSize(int32_t handle = -1);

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
        static int32_t m_destHandle;
        static int32_t m_sourceHandle;
        static float m_cursorX;
        static float m_cursorY;

        static int32_t m_textCols;
        static int32_t m_textRows;
        static int32_t m_fontWidth;
        static int32_t m_fontHeight;
        static int32_t m_cursorCol;
        static int32_t m_cursorRow;
        static bool m_cursorVisible;
        static uint8_t m_textFg;
        static uint8_t m_textBg;
        static std::vector<TextCell> m_textBuffer;
        static bool m_textDirty;
        static bool m_resizable;
        static bool m_initiallyHidden;
        static std::mutex m_textMutex;

        // Image/texture/render-target storage lives in qbx_graphics.cpp to avoid
        // leaking raylib types into this header.
    };

} // namespace QBC

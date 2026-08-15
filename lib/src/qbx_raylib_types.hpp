#pragma once

// Minimal replacement for the Raylib type/constant definitions used by the
// QBX64 runtime.  This header intentionally does not pull in any third-party
// code; it only declares the structs and enumerations that the runtime and
// the OpenGL renderer (rlgl) agreed on.  Math types (Vector2/3/4, Matrix,
// Quaternion) are intentionally omitted here and provided by raymath.h/rlgl.h.

#include <cstdint>

// Color, 4 components, R8G8B8A8 (32bit)
// NOTE: This is the *logical* RGBA Color used at the rlgl boundary; the
// QBX runtime uses a separate QBX::Color type that stores pixels in BGRA
// memory order.
typedef struct Color {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

// Rectangle, 4 components
typedef struct Rectangle {
    float x;
    float y;
    float width;
    float height;
} Rectangle;

// Image, pixel data stored in CPU memory (RAM)
typedef struct Image {
    void *data;
    int width;
    int height;
    int mipmaps;
    int format;
} Image;

// Texture, tex data stored in GPU memory (VRAM)
typedef struct Texture {
    unsigned int id;
    int width;
    int height;
    int mipmaps;
    int format;
} Texture;

typedef Texture Texture2D;
typedef Texture TextureCubemap;

// RenderTexture, fbo for texture rendering
typedef struct RenderTexture {
    unsigned int id;
    Texture texture;
    Texture depth;
} RenderTexture;

typedef RenderTexture RenderTexture2D;

// Font character glyph info
typedef struct GlyphInfo {
    int value;
    int offsetX;
    int offsetY;
    int advanceX;
    Image image;
} GlyphInfo;

// Font, font texture and GlyphInfo array data
typedef struct Font {
    int baseSize;
    int glyphCount;
    int glyphPadding;
    Texture2D texture;
    Rectangle *recs;
    GlyphInfo *glyphs;
} Font;

// Pixel formats
// NOTE: Values must match the Raylib PixelFormat enumeration because rlgl
// internally maps these integer format ids to OpenGL texture formats.
inline constexpr int PIXELFORMAT_UNCOMPRESSED_GRAYSCALE = 1;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA = 2;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R5G6B5 = 3;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R8G8B8 = 4;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R5G5B5A1 = 5;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R4G4B4A4 = 6;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 = 7;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R32 = 8;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R32G32B32 = 9;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R32G32B32A32 = 10;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R16 = 11;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R16G16B16 = 12;
inline constexpr int PIXELFORMAT_UNCOMPRESSED_R16G16B16A16 = 13;

// Trace log levels
inline constexpr int LOG_ALL = 0;
inline constexpr int LOG_TRACE = 1;
inline constexpr int LOG_DEBUG = 2;
inline constexpr int LOG_INFO = 3;
inline constexpr int LOG_WARNING = 4;
inline constexpr int LOG_ERROR = 5;
inline constexpr int LOG_FATAL = 6;
inline constexpr int LOG_NONE = 7;

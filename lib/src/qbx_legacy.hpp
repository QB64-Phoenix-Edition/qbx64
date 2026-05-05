#pragma once

#include "qbx64.hpp"
#include "qbx_console.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_graphics.hpp"
#include "qbx_math.hpp"
#include "qbx_memory.hpp"
#include "qbx_system.hpp"
#include <string_view>

namespace QBC {

    // Legacy functions/variables in qbx64 namespace
    extern uint32_t var_uint32_qbs_tmp_base;
    extern uint32_t var_uint32_qbs_tmp_list_nexti;
    extern int32_t var_int32_qbevent;

    // Graphics stubs (mapped to Graphics class)
    inline uint32_t func__rgb32(int32_t r, int32_t g, int32_t b, int32_t a = 255) {
        return Graphics::RGB32(r, g, b, a);
    }

    inline int32_t func__newimage(int32_t w, int32_t h, int32_t bpp) {
        return Graphics::NewImage(w, h, bpp);
    }

    inline void sub__dest(int32_t handle) {
        Graphics::Dest(handle);
    }

    inline void sub__source(int32_t handle) {
        Graphics::Source(handle);
    }

    inline void sub_cls(uint32_t color = 0, int32_t method = 0) {
        Graphics::Cls(color, method);
    }

    inline void sub_line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags) {
        Graphics::Line(x1, y1, x2, y2, color, style, pattern, flags);
    }

    inline int32_t func__width(int32_t handle) {
        return Graphics::GetWidth(handle);
    }

    inline int32_t func__height(int32_t handle) {
        return Graphics::GetHeight(handle);
    }

    inline int32_t func__pixelsize(int32_t handle) {
        return Graphics::GetPixelSize(handle);
    }

    inline void sub_screen(int32_t mode) {
        Graphics::Screen(mode);
    }

    inline void sub_pset(float x, float y, uint32_t color, int32_t flags = 0) {
        Graphics::PSet(x, y, color, flags);
    }

    inline void sub_preset(float x, float y, uint32_t color, int32_t flags = 0) {
        Graphics::PSet(x, y, color, flags);
    }

    inline void sub_circle(double x, double y, double r, uint32_t color, double start = 0, double end = 6.283185307179586, double aspect = 1.0,
                           int32_t flags = 0) {
        Graphics::Circle(x, y, r, color, start, end, aspect, flags);
    }

    inline void sub__display() {
        Graphics::Present();
    }

    void makefit(std::string_view s);
    void qbs_cleanup(uint32_t base, int32_t limit);

    // Array bounds checking helper
    inline int64_t array_check(int64_t index, int64_t size) {
        if (index < 0 || index >= size) {
            Error_SetPending(Error::SubscriptOutOfRange);
        }
        return index;
    }

    // PRINT USING formatting helpers for different numeric types
    int32_t print_using(std::string_view format, int32_t pos, DString &text, std::string_view value);
    int32_t print_using_single(std::string_view format, float value, int32_t pos, DString &text);
    int32_t print_using_double(std::string_view format, double value, int32_t pos, DString &text);
    int32_t print_using_float(std::string_view format, long double value, int32_t pos, DString &text);
    int32_t print_using_integer64(std::string_view format, int64_t value, int32_t pos, DString &text);
    int32_t print_using_uinteger64(std::string_view format, uint64_t value, int32_t pos, DString &text);

    // DString output helper
    DString func_spc(int32_t count);

    // DString/Compression helpers used by generated code
    int64_t funcscompare(std::string_view a, std::string_view b);
    DString func__base64encode(std::string_view input);
    DString func__base64decode(std::string_view input);
    DString func__deflate(std::string_view input, int32_t level, int32_t hasLevelArg);
    DString func__inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg);

} // namespace QBC

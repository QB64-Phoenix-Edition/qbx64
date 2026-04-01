#pragma once

#include "qbx64.hpp"
#include "qbx_console.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_graphics.hpp"
#include "qbx_math.hpp"
#include "qbx_memory.hpp"
#include "qbx_system.hpp"

namespace qbx64 {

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

    void makefit(const String &s);
    void qbs_cleanup(uint32_t base, int32_t limit);
    void __qb64pe_init_fixed(String *s, intptr_t len);
    void __qb64pe_assign_fixed(String *target, intptr_t length, const String &source);
    void __qb64pe_ensure_string_target(String *s);
    void __qb64pe_ensure_fixed_string_target(String *s, intptr_t len);
    void __qb64pe_free_string_range(String *s, intptr_t start, intptr_t count);
    void __qb64pe_assign_string(String *target, const String &source);
    void __qb64pe_init_string_array(String *s, intptr_t start, intptr_t count);

    // Bit-width normalization for _BIT * N types.
    // Masks val to `bits` bits then sign-extends for signed, or just masks for unsigned.
    inline int64_t __qb64pe_norm_sbit(int64_t val, int32_t bits) {
        if (bits <= 0 || bits >= 64)
            return val;
        int64_t mask = (int64_t(1) << bits) - 1;
        val &= mask;
        if (val & (int64_t(1) << (bits - 1)))
            val |= ~mask;
        return val;
    }

    inline uint64_t __qb64pe_norm_ubit(uint64_t val, int32_t bits) {
        if (bits <= 0 || bits >= 64)
            return val;
        return val & ((uint64_t(1) << bits) - 1);
    }

    // Array bounds checking helper
    inline int64_t array_check(int64_t index, int64_t size) {
        if (index < 0 || index >= size) {
            var_int32_new_error = 9; // Subscript out of range
        }
        return index;
    }

    // PRINT USING formatting helpers for different numeric types
    int32_t print_using(const String &format, int32_t pos, String &text, const String &value);
    int32_t print_using_single(const String &format, float value, int32_t pos, String &text);
    int32_t print_using_double(const String &format, double value, int32_t pos, String &text);
    int32_t print_using_float(const String &format, long double value, int32_t pos, String &text);
    int32_t print_using_integer64(const String &format, int64_t value, int32_t pos, String &text);
    int32_t print_using_uinteger64(const String &format, uint64_t value, int32_t pos, String &text);

    // String output helper
    String func_spc(int32_t count);

    // String/Compression helpers used by generated code
    int64_t funcscompare(const String &a, const String &b);
    String func__base64encode(const String &input);
    String func__base64decode(const String &input);
    String func__deflate(const String &input, int32_t level, int32_t hasLevelArg);
    String func__inflate(const String &input, int32_t originalSize, int32_t hasOriginalSizeArg);

} // namespace qbx64

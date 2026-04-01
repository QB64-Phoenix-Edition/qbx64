#pragma once

#include "qbx64.hpp"

namespace qbx64 {

// Legacy functions/variables in qbx64 namespace
extern uint32_t qbs_tmp_base;
extern uint32_t qbs_tmp_list_nexti;
extern int32_t qbevent;
extern uint32_t r;

// Graphics stubs
uint32_t func__rgb32(int32_t r, int32_t g, int32_t b, int32_t a = 255);
int32_t func__newimage(int32_t w, int32_t h, int32_t bpp);
void sub__dest(int32_t handle);
void sub__source(int32_t handle);
void sub_cls(uint32_t color = 0, int32_t method = 0);
void sub_line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags);
int32_t func__width(int32_t handle);
int32_t func__height(int32_t handle);
int32_t func__pixelsize(int32_t handle);

// File/System stubs
void sub_chdir(const String& path);
void sub_kill(const String& path);
void sub_open(const String& path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary);
void sub_close(int32_t fileNum, int32_t all);
int32_t func_freefile();
void sub_put(int32_t fileNum, int64_t pos, const String& data, int32_t hasPos);
String func__startdir();
int32_t func__console();

// Memory stubs
mem_block func__memnew(intptr_t size);
void sub__memfree(mem_block* block);
mem_block func__memimage(int32_t handle, int32_t flags = 0);
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes);
void __qb64pe_memput(mem_block* blk, intptr_t off, void* src, intptr_t bytes);
void __qb64pe_memget_string(mem_block* blk, intptr_t off, String& dst);
void __qb64pe_memput_string(mem_block* blk, intptr_t off, const String& src);

// Utility stubs
void sub_swap(void* a, void* b, size_t size);
double func_rnd(float n = 1.0f);
void sub_randomize(double seed, int32_t hasSeed);
String func_space(int32_t n);

// Internal stubs
void evnt(int32_t id, int32_t event, const char* file);
void sub_end();
void error(int32_t code);
bool is_error_pending();
void makefit(const String& s);
void qbs_cleanup(uint32_t base, int32_t limit);
void __qb64pe_init_fixed(String* s, intptr_t len);
void __qb64pe_assign_fixed(String* target, intptr_t length, const String& source);
void __qb64pe_ensure_string_target(String* s);
void __qb64pe_ensure_fixed_string_target(String* s, intptr_t len);
void __qb64pe_free_qbs_range(String* s, intptr_t start, intptr_t count);
void __qb64pe_assign_string(String* target, const String& source);

// Deprecated/Legacy compatibility (to be removed)
qbs* qbs_new(intptr_t len, int32_t temp);
void qbs_set(qbs* dest, qbs* src);
void qbs_free(qbs* s);
intptr_t qbs_len(qbs* s);
qbs* qbs_add(qbs* s1, qbs* s2);
qbs* qbs_ltrim(qbs* s);
void qbs_print(qbs* s, int32_t newline);
qbs* qbs_new_txt(const char* s);
qbs* qbs_new_txt_len(const char* s, intptr_t len);
qbs* qbs_str(double v);
int32_t qbs_asc(qbs* s, intptr_t pos);
qbs* func_chr(int32_t code);
qbs* func_hex(int64_t value, int32_t digits);
qbs* func_mid(qbs* s, intptr_t start, intptr_t count, int32_t useCount);
intptr_t func_instr(void* dummy, qbs* s1, qbs* s2, intptr_t start);
qbs* qbs_right(qbs* s, intptr_t count);

} // namespace qbx64

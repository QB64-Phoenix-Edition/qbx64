#pragma once

#include "qbx64.hpp"

namespace qbx64 {

// Forward declarations for qbs and mem_block are in qbx64.hpp

// Legacy functions/variables in qbx64 namespace
extern qbs* nothingstring;
extern uint32_t qbs_tmp_base;
extern uint32_t qbs_tmp_list_nexti;
extern int32_t qbevent;
extern uint32_t r;

qbs* qbs_new(intptr_t len, int32_t temp);
qbs* qbs_new_txt(const char* s);
qbs* qbs_new_txt_len(const char* s, intptr_t len);
void qbs_set(qbs* dest, qbs* src);
void qbs_free(qbs* s);
intptr_t qbs_len(qbs* s);
qbs* qbs_add(qbs* s1, qbs* s2);
qbs* qbs_ltrim(qbs* s);
void qbs_print(qbs* s, int32_t newline);
void makefit(qbs* s);
void qbs_cleanup(uint32_t base, int32_t limit);

// Legacy stubs
void sub__dest(int32_t d);
void sub__source(int32_t s);
int32_t func__console();
void evnt(int32_t id, int32_t event, const char* file);
void sub_end();
void error(int32_t code);
bool is_error_pending();
mem_block func__mem_at_offset(intptr_t offset, intptr_t size);
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes);

qbs* qbs_new_cmem(intptr_t len, int32_t temp);
int32_t qbs_asc(qbs* s, intptr_t pos);
qbs* func_chr(int32_t code);
qbs* func_hex(int64_t value, int32_t digits);
qbs* qbs_right(qbs* s, intptr_t count);
qbs* func_mid(qbs* s, intptr_t start, intptr_t count, int32_t useCount);

template <typename T>
T qbs_val(qbs* s) {
    if (!s || s->len == 0) return 0;
    return (T)atof((const char*)s->chr);
}

} // namespace qbx64

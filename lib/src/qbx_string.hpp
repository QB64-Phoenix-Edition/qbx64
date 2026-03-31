#pragma once

#include "qbx64.hpp"
#include <string>
#include <iostream>

namespace qbx64 {

class String {
public:
    String();
    String(const char* s);
    String(const std::string& s);
    String(const String& other);
    String(String&& other) noexcept;
    ~String();

    String& operator=(const String& other);
    String& operator=(String&& other) noexcept;

    size_t Length() const;
    const char* Data() const;

    // BASIC-like operations
    static String Left(const String& s, Int64 count);
    static String Right(const String& s, Int64 count);
    static String Mid(const String& s, Int64 start, Int64 count = -1);
    static String UCase(const String& s);
    static String LCase(const String& s);
    static String Trim(const String& s);

    bool operator==(const String& other) const;
    bool operator!=(const String& other) const;
    String operator+(const String& other) const;

private:
    std::string m_data;
};

} // namespace qbx64

// Legacy functions in global namespace
extern qbs* nothingstring;
extern uint32 qbs_tmp_base;
extern uint32 qbs_tmp_list_nexti;
extern int32 qbevent;
extern uint32 r;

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
void qbs_cleanup(qbs* base, int32_t limit);

// Legacy stubs
void sub__dest(int32_t d);
void sub__source(int32_t s);
int32_t func__console();
void evnt(int32_t id, int32_t event, const char* file);
void sub_end();
mem_block func__mem_at_offset(intptr_t offset, intptr_t size);
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes);

#include "qbx_string.hpp"
#include "qbx_legacy.hpp"
#include <algorithm>
#include <cstring>
#include <cctype>
#include <sstream>
#include <iostream>
#include <ctime>

namespace qbx64 {

String::String() : m_data("") {}

String::String(const char* s) : m_data(s ? s : "") {}

String::String(const char* s, intptr_t len) : m_data(s && len > 0 ? std::string(s, (size_t)len) : "") {}

String::String(const std::string& s) : m_data(s) {}

String::String(const String& other) : m_data(other.m_data) {}

String::String(String&& other) noexcept : m_data(std::move(other.m_data)) {}

String::~String() = default;

String& String::operator=(const String& other) {
    if (this != &other) {
        m_data = other.m_data;
    }
    return *this;
}

String& String::operator=(String&& other) noexcept {
    if (this != &other) {
        m_data = std::move(other.m_data);
    }
    return *this;
}

intptr_t String::Length() const {
    return static_cast<intptr_t>(m_data.length());
}

const char* String::Data() const {
    return m_data.c_str();
}

String String::Left(const String& s, int64_t count) {
    if (count <= 0) return String();
    if (count >= s.Length()) return s;
    return String(s.m_data.substr(0, (size_t)count));
}

String String::Right(const String& s, int64_t count) {
    if (count <= 0) return String();
    if (count >= s.Length()) return s;
    return String(s.m_data.substr(s.Length() - (size_t)count));
}

String String::Mid(const String& s, int64_t start, int64_t count) {
    if (start <= 0) start = 1;
    if (start > s.Length()) return String();
    size_t sub_start = (size_t)start - 1;
    if (count < 0) return String(s.m_data.substr(sub_start));
    return String(s.m_data.substr(sub_start, (size_t)count));
}

String String::UCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::toupper(c); });
    return String(data);
}

String String::LCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
    return String(data);
}

String String::LTrim(const String& s) {
    std::string data = s.m_data;
    data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    return String(data);
}

String String::RTrim(const String& s) {
    std::string data = s.m_data;
    data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), data.end());
    return String(data);
}

String String::Trim(const String& s) {
    return RTrim(LTrim(s));
}

String String::Chr(int32_t code) {
    char c = static_cast<char>(code);
    return String(&c, 1);
}

int32_t String::Asc(const String& s, intptr_t pos) {
    if (pos < 1 || pos > s.Length()) return 0;
    return static_cast<uint8_t>(s.m_data[(size_t)pos - 1]);
}

String String::Hex(int64_t value) {
    std::stringstream ss;
    ss << std::hex << std::uppercase << value;
    return String(ss.str());
}

double String::Val(const String& s) {
    try {
        return std::stod(s.m_data);
    } catch (...) {
        return 0.0;
    }
}

String String::Str(double value) {
    std::stringstream ss;
    ss << value;
    return String(ss.str());
}

bool String::operator==(const String& other) const {
    return m_data == other.m_data;
}

bool String::operator!=(const String& other) const {
    return m_data != other.m_data;
}

bool String::operator<(const String& other) const {
    return m_data < other.m_data;
}

bool String::operator>(const String& other) const {
    return m_data > other.m_data;
}

bool String::operator<=(const String& other) const {
    return m_data <= other.m_data;
}

bool String::operator>=(const String& other) const {
    return m_data >= other.m_data;
}

String String::operator+(const String& other) const {
    return String(m_data + other.m_data);
}

mem_lock* mem_lock_tmp = nullptr;
void new_mem_lock() {}
void free_mem_lock(mem_lock* lock) { (void)lock; }

uint32_t qbs_tmp_base = 0;
uint32_t qbs_tmp_list_nexti = 0;
int32_t qbevent = 1;

void makefit(const String& s) { (void)s; }
void makefit(qbs* s) { (void)s; }
void qbs_cleanup(uint32_t base, int32_t limit) { (void)base; (void)limit; }

void sub__dest(int32_t d) { (void)d; }
void sub__source(int32_t s) { (void)s; }
int32_t func__console() { return 0; }
void evnt(int32_t id, int32_t event, const char* file) { (void)id; (void)event; (void)file; }
void sub_end() { 
    TraceLog(LOG_INFO, "Runtime: sub_end called");
    std::exit(0); 
}
void error(int32_t code) { 
    TraceLog(LOG_ERROR, "Runtime: error called with code %d", code);
    std::exit(99); 
}
bool is_error_pending() { return false; }
mem_block func__mem_at_offset(intptr_t offset, int64_t size) { return { offset, size, 0, 1 }; }
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes) { 
    (void)blk; (void)bytes;
    return (void*)off; 
}

uint32_t func__rgb32(int32_t r, int32_t g, int32_t b, int32_t a) { (void)r; (void)g; (void)b; (void)a; return 0; }
int32_t func__newimage(int32_t w, int32_t h, int32_t bpp) { 
    TraceLog(LOG_INFO, "Runtime: func__newimage(%d, %d, %d)", w, h, bpp);
    return 1; 
}
void sub_cls(uint32_t color, int32_t method) { (void)color; (void)method; }
void sub_line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags) { (void)x1; (void)y1; (void)x2; (void)y2; (void)color; (void)style; (void)pattern; (void)flags; }
int32_t func__width(int32_t handle) { (void)handle; return 1280; }
int32_t func__height(int32_t handle) { (void)handle; return 720; }
int32_t func__pixelsize(int32_t handle) { (void)handle; return 4; }

void sub_chdir(const String& path) { TraceLog(LOG_INFO, "Runtime: sub_chdir(%s)", path.Data()); }
void sub_kill(const String& path) { TraceLog(LOG_INFO, "Runtime: sub_kill(%s)", path.Data()); }
void sub_open(const String& path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary) { 
    TraceLog(LOG_INFO, "Runtime: sub_open(%s, %d, %d, %d, %d, %d, %d)", path.Data(), mode, access, lock, fileNum, reclen, isBinary); 
}
void sub_close(int32_t fileNum, int32_t all) { TraceLog(LOG_INFO, "Runtime: sub_close(%d, %d)", fileNum, all); }
int32_t func_freefile() { return 1; }
void sub_put(int32_t fileNum, int64_t pos, const String& data, int32_t hasPos) { 
    TraceLog(LOG_INFO, "Runtime: sub_put(%d, %lld, [string len %ld], %d)", fileNum, pos, data.Length(), hasPos); 
}
String func__startdir() { return String("."); }

mem_block func__memnew(intptr_t size) { 
    TraceLog(LOG_INFO, "Runtime: func__memnew(%ld)", size);
    void* ptr = std::malloc((size_t)size);
    if (ptr) std::memset(ptr, 0, (size_t)size);
    return { (intptr_t)ptr, (int64_t)size, 0, 1 }; 
}
void sub__memfree(mem_block* block) { 
    if (block) {
        TraceLog(LOG_INFO, "Runtime: sub__memfree(offset=%ld)", block->offset);
        if (block->offset) std::free((void*)block->offset); 
        block->offset = 0; 
    }
}
mem_block func__memimage(int32_t handle, int32_t flags) { 
    TraceLog(LOG_INFO, "Runtime: func__memimage(%d, %d)", handle, flags);
    size_t size = 1280 * 720 * 4;
    void* ptr = std::malloc(size);
    if (ptr) std::memset(ptr, 0, size);
    return { (intptr_t)ptr, (int64_t)size, 0, 1 }; 
}
void __qb64pe_memput(mem_block* blk, intptr_t off, void* src, intptr_t bytes) { 
    (void)blk;
    if (off && src) {
        std::memcpy((void*)off, src, (size_t)bytes); 
    }
}
void __qb64pe_memget_string(mem_block* blk, intptr_t off, String& dst) { 
    (void)blk; (void)off; (void)dst; 
}
void __qb64pe_memput_string(mem_block* blk, intptr_t off, const String& src) { 
    (void)blk;
    if (off) {
        std::memcpy((void*)off, src.Data(), (size_t)src.Length());
    }
}

void sub_swap(void* a, void* b, size_t size) {
    if (!a || !b) return;
    char* ca = (char*)a;
    char* cb = (char*)b;
    for (size_t i = 0; i < size; ++i) {
        char tmp = ca[i];
        ca[i] = cb[i];
        cb[i] = tmp;
    }
}
double func_rnd(float n) { (void)n; return (double)std::rand() / RAND_MAX; }
void sub_randomize(double seed, int32_t hasSeed) { 
    TraceLog(LOG_INFO, "Runtime: sub_randomize(%f, %d)", seed, hasSeed);
    std::srand(hasSeed ? (unsigned int)seed : (unsigned int)std::time(nullptr)); 
}
String func_space(int32_t n) { return String(std::string((size_t)n, ' ')); }

void __qb64pe_init_fixed(String* s, intptr_t len) {
    if (s) *s = String(std::string((size_t)len, ' '));
}

void __qb64pe_assign_fixed(String* target, intptr_t length, const String& source) {
    if (!target) return;
    std::string s = source.Data();
    if ((intptr_t)s.length() > length) {
        s = s.substr(0, (size_t)length);
    } else {
        s.append((size_t)(length - s.length()), ' ');
    }
    *target = String(s);
}

void __qb64pe_ensure_string_target(String* s) { (void)s; }
void __qb64pe_ensure_fixed_string_target(String* s, intptr_t len) { (void)s; (void)len; }
void __qb64pe_free_qbs_range(String* s, intptr_t start, intptr_t count) { (void)s; (void)start; (void)count; }
void __qb64pe_assign_string(String* target, const String& source) { if (target) *target = source; }

// Deprecated legacy implementation
static qbs _nothingstring = { (uint8_t*)"", 0, 1, 1, 0, 0, 0, 0 };
qbs* nothingstring = &_nothingstring;

qbs* qbs_new(intptr_t len, int32_t temp) {
    qbs* s = (qbs*)std::calloc(1, sizeof(qbs));
    if (len > 0) {
        s->chr = (uint8_t*)std::calloc(1, (size_t)len + 1);
        s->len = len;
    } else {
        s->chr = (uint8_t*)"";
    }
    s->temp = temp;
    s->tmp = temp;
    return s;
}

void qbs_set(qbs* dest, qbs* src) {
    if (!dest || dest->fixed) return;
    if (dest->chr && dest->len > 0) std::free(dest->chr);
    if (src && src->len > 0) {
        dest->chr = (uint8_t*)std::malloc((size_t)src->len + 1);
        std::memcpy(dest->chr, src->chr, (size_t)src->len);
        dest->chr[src->len] = 0;
        dest->len = src->len;
    } else {
        dest->chr = (uint8_t*)"";
        dest->len = 0;
    }
}

void qbs_free(qbs* s) {
    if (!s || s->static_mem) return;
    if (s->chr && s->len > 0) std::free(s->chr);
    std::free(s);
}

intptr_t qbs_len(qbs* s) {
    return s ? s->len : 0;
}

qbs* qbs_add(qbs* s1, qbs* s2) {
    intptr_t l1 = qbs_len(s1);
    intptr_t l2 = qbs_len(s2);
    qbs* res = qbs_new(l1 + l2, 1);
    if (l1 > 0) std::memcpy(res->chr, s1->chr, (size_t)l1);
    if (l2 > 0) std::memcpy(res->chr + l1, s2->chr, (size_t)l2);
    return res;
}

qbs* qbs_ltrim(qbs* s) {
    if (!s || s->len == 0) return qbs_new(0, 1);
    intptr_t i = 0;
    while (i < s->len && isspace(s->chr[i])) i++;
    if (i == s->len) return qbs_new(0, 1);
    return qbs_new_txt_len((const char*)s->chr + i, s->len - i);
}

void qbs_print(qbs* s, int32_t newline) {
    if (s && s->len > 0) {
        std::fwrite(s->chr, 1, (size_t)s->len, stdout);
    }
    if (newline) {
        std::putchar('\n');
    }
    std::fflush(stdout);
}

qbs* qbs_new_txt(const char* s) {
    intptr_t len = s ? (intptr_t)std::strlen(s) : 0;
    qbs* res = qbs_new(len, 1);
    if (len > 0) std::memcpy(res->chr, s, (size_t)len);
    return res;
}

qbs* qbs_new_txt_len(const char* s, intptr_t len) {
    qbs* res = qbs_new(len, 1);
    if (len > 0 && s) std::memcpy(res->chr, s, (size_t)len);
    return res;
}

qbs* qbs_str(double v) {
    char buf[64];
    std::sprintf(buf, "%g", v);
    return qbs_new_txt(buf);
}

qbs* qbs_new_cmem(intptr_t len, int32_t temp) { return qbs_new(len, temp); }
int32_t qbs_asc(qbs* s, intptr_t pos) { return (s && pos >= 1 && pos <= s->len) ? s->chr[pos - 1] : 0; }
qbs* func_chr(int32_t code) { char c = (char)code; return qbs_new_txt_len(&c, 1); }
qbs* func_hex(int64_t value, int32_t digits) { (void)digits; char buf[64]; std::sprintf(buf, "%llX", (unsigned long long)value); return qbs_new_txt(buf); }
qbs* func_mid(qbs* s, intptr_t start, intptr_t count, int32_t useCount) {
    if (!s || start > s->len || start < 1) return qbs_new(0, 1);
    intptr_t len = s->len - start + 1;
    if (useCount && count < len) len = count;
    if (len <= 0) return qbs_new(0, 1);
    return qbs_new_txt_len((const char*)s->chr + start - 1, len);
}

intptr_t func_instr(void* dummy, qbs* s1, qbs* s2, intptr_t start) {
    (void)dummy;
    if (!s1 || !s2 || start > s1->len) return 0;
    if (start < 1) start = 1;
    const char* p1 = (const char*)s1->chr + start - 1;
    const char* res = std::strstr(p1, (const char*)s2->chr);
    return res ? (res - (const char*)s1->chr + 1) : 0;
}

qbs* qbs_right(qbs* s, intptr_t count) {
    if (!s || count <= 0) return qbs_new(0, 1);
    if (count >= s->len) return s;
    return qbs_new_txt_len((const char*)s->chr + s->len - count, count);
}

} // namespace qbx64

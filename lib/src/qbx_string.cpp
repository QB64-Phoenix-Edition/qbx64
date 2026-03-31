#include "qbx_string.hpp"
#include <algorithm>
#include <cstring>
#include <cctype>

namespace qbx64 {

String::String() : m_data("") {}

String::String(const char* s) : m_data(s ? s : "") {}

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

size_t String::Length() const {
    return m_data.length();
}

const char* String::Data() const {
    return m_data.c_str();
}

String String::Left(const String& s, int64_t count) {
    if (count <= 0) return qbx64::String();
    if (count >= static_cast<int64_t>(s.Length())) return s;
    return qbx64::String(s.m_data.substr(0, count));
}

String String::Right(const String& s, int64_t count) {
    if (count <= 0) return qbx64::String();
    if (count >= static_cast<int64_t>(s.Length())) return s;
    return qbx64::String(s.m_data.substr(s.Length() - count));
}

String String::Mid(const String& s, int64_t start, int64_t count) {
    if (start <= 0) start = 1;
    if (start > static_cast<int64_t>(s.Length())) return qbx64::String();
    if (count < 0) return qbx64::String(s.m_data.substr(start - 1));
    return qbx64::String(s.m_data.substr(start - 1, count));
}

String String::UCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::toupper(c); });
    return qbx64::String(data);
}

String String::LCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
    return qbx64::String(data);
}

String String::Trim(const String& s) {
    std::string data = s.m_data;
    data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), data.end());
    return qbx64::String(data);
}

bool String::operator==(const String& other) const {
    return m_data == other.m_data;
}

bool String::operator!=(const String& other) const {
    return m_data != other.m_data;
}

String String::operator+(const String& other) const {
    return qbx64::String(m_data + other.m_data);
}

mem_lock* mem_lock_tmp = nullptr;
void new_mem_lock() {}
void free_mem_lock(mem_lock* lock) { (void)lock; }

// Legacy implementation
static qbs _nothingstring = { (uint8_t*)"", 0, 1, 1, 0, 0, 0, 0 };
qbs* nothingstring = &_nothingstring;
uint32_t qbs_tmp_base = 0;
uint32_t qbs_tmp_list_nexti = 0;
int32_t qbevent = 1;

qbs* qbs_new(intptr_t len, int32_t temp) {
    qbs* s = (qbs*)std::calloc(1, sizeof(qbs));
    if (len > 0) {
        s->chr = (uint8_t*)std::calloc(1, len + 1);
        s->len = len;
    } else {
        s->chr = (uint8_t*)"";
    }
    s->temp = temp;
    s->tmp = temp;
    return s;
}

qbs* qbs_new_txt(const char* s) {
    if (!s) return qbx64::nothingstring;
    intptr_t len = std::strlen(s);
    qbs* res = qbx64::qbs_new(len, 1);
    std::memcpy(res->chr, s, len);
    return res;
}

qbs* qbs_new_txt_len(const char* s, intptr_t len) {
    if (!s || len <= 0) return qbx64::nothingstring;
    qbs* res = qbx64::qbs_new(len, 1);
    std::memcpy(res->chr, s, len);
    return res;
}

void qbs_set(qbs* dest, qbs* src) {
    if (!dest || dest == qbx64::nothingstring || dest->fixed) return;
    if (dest->chr && dest->len > 0) std::free(dest->chr);
    if (src && src->len > 0) {
        dest->chr = (uint8_t*)std::malloc(src->len + 1);
        std::memcpy(dest->chr, src->chr, src->len);
        dest->chr[src->len] = 0;
        dest->len = src->len;
    } else {
        dest->chr = (uint8_t*)"";
        dest->len = 0;
    }
}

void qbs_free(qbs* s) {
    if (!s || s == qbx64::nothingstring || s->static_mem) return;
    if (s->chr && s->len > 0) std::free(s->chr);
    std::free(s);
}

intptr_t qbs_len(qbs* s) {
    return s ? s->len : 0;
}

qbs* qbs_add(qbs* s1, qbs* s2) {
    intptr_t l1 = qbx64::qbs_len(s1);
    intptr_t l2 = qbx64::qbs_len(s2);
    qbs* res = qbx64::qbs_new(l1 + l2, 1);
    if (l1 > 0) std::memcpy(res->chr, s1->chr, l1);
    if (l2 > 0) std::memcpy(res->chr + l1, s2->chr, l2);
    return res;
}

qbs* qbs_ltrim(qbs* s) {
    if (!s || s->len == 0) return qbx64::nothingstring;
    intptr_t i = 0;
    while (i < (intptr_t)s->len && std::isspace(s->chr[i])) i++;
    if (i == (intptr_t)s->len) return qbx64::nothingstring;
    return qbx64::qbs_new_txt_len((const char*)s->chr + i, s->len - i);
}

void qbs_print(qbs* s, int32_t newline) {
    if (s && s->len > 0) {
        std::fwrite(s->chr, 1, s->len, stdout);
    }
    if (newline) {
        std::putchar('\n');
    }
    std::fflush(stdout);
}

void makefit(qbs* s) { (void)s; }
void qbs_cleanup(uint32_t base, int32_t limit) { (void)base; (void)limit; }

void sub__dest(int32_t d) { (void)d; }
void sub__source(int32_t s) { (void)s; }
int32_t func__console() { return 0; }
void evnt(int32_t id, int32_t event, const char* file) { (void)id; (void)event; (void)file; }
void sub_end() { std::exit(0); }
void error(int32_t code) { (void)code; std::exit(99); }
bool is_error_pending() { return false; }
mem_block func__mem_at_offset(intptr_t offset, intptr_t size) { return { (void*)offset, (int64_t)size, 0, 1 }; }
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes) { (void)bytes; return blk ? (uint8_t*)blk->offset + off : nullptr; }

qbs* qbs_new_cmem(intptr_t len, int32_t temp) { return qbx64::qbs_new(len, temp); }
int32_t qbs_asc(qbs* s, intptr_t pos) { return (s && pos >= 1 && pos <= s->len) ? s->chr[pos - 1] : 0; }
qbs* func_chr(int32_t code) { char c = (char)code; return qbx64::qbs_new_txt_len(&c, 1); }
qbs* func_hex(int64_t value, int32_t digits) { (void)digits; char buf[64]; std::sprintf(buf, "%llX", (unsigned long long)value); return qbx64::qbs_new_txt(buf); }
qbs* qbs_right(qbs* s, intptr_t count) {
    if (!s || count <= 0) return qbx64::nothingstring;
    if (count >= s->len) return s;
    return qbx64::qbs_new_txt_len((const char*)s->chr + s->len - count, count);
}

qbs* func_mid(qbs* s, intptr_t start, intptr_t count, int32_t useCount) {
    if (!s || start > s->len || start < 1) return qbx64::nothingstring;
    intptr_t len = s->len - start + 1;
    if (useCount && count < len) len = count;
    if (len <= 0) return qbx64::nothingstring;
    return qbx64::qbs_new_txt_len((const char*)s->chr + start - 1, len);
}

} // namespace qbx64

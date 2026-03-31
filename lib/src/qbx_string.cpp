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

String String::Left(const String& s, Int64 count) {
    if (count <= 0) return String();
    if (count >= static_cast<Int64>(s.Length())) return s;
    return String(s.m_data.substr(0, count));
}

String String::Right(const String& s, Int64 count) {
    if (count <= 0) return String();
    if (count >= static_cast<Int64>(s.Length())) return s;
    return String(s.m_data.substr(s.Length() - count));
}

String String::Mid(const String& s, Int64 start, Int64 count) {
    if (start <= 0) start = 1;
    if (start > static_cast<Int64>(s.Length())) return String();
    if (count < 0) return String(s.m_data.substr(start - 1));
    return String(s.m_data.substr(start - 1, count));
}

String String::UCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return std::toupper(c); });
    return String(data);
}

String String::LCase(const String& s) {
    std::string data = s.m_data;
    std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return std::tolower(c); });
    return String(data);
}

String String::Trim(const String& s) {
    std::string data = s.m_data;
    data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), data.end());
    return String(data);
}

bool String::operator==(const String& other) const {
    return m_data == other.m_data;
}

bool String::operator!=(const String& other) const {
    return m_data != other.m_data;
}

String String::operator+(const String& other) const {
    return String(m_data + other.m_data);
}

} // namespace qbx64

// Legacy implementation
static qbs _nothingstring = { (uint8_t*)"", 0, 1, 1, 0 };
qbs* nothingstring = &_nothingstring;
uint32 qbs_tmp_base = 0;
uint32 qbs_tmp_list_nexti = 0;
int32 qbevent = 1;
uint32 r = 1;

qbs* qbs_new(intptr_t len, int32_t temp) {
    qbs* s = (qbs*)calloc(1, sizeof(qbs));
    if (len > 0) {
        s->chr = (uint8_t*)calloc(1, len + 1);
        s->len = len;
    } else {
        s->chr = (uint8_t*)"";
    }
    s->temp = temp;
    return s;
}

qbs* qbs_new_txt(const char* s) {
    if (!s) return nothingstring;
    intptr_t len = strlen(s);
    qbs* res = qbs_new(len, 1);
    memcpy(res->chr, s, len);
    return res;
}

qbs* qbs_new_txt_len(const char* s, intptr_t len) {
    if (!s || len <= 0) return nothingstring;
    qbs* res = qbs_new(len, 1);
    memcpy(res->chr, s, len);
    return res;
}

void qbs_set(qbs* dest, qbs* src) {
    if (!dest || dest == nothingstring || dest->fixed) return;
    if (dest->chr && dest->len > 0) free(dest->chr);
    if (src && src->len > 0) {
        dest->chr = (uint8_t*)malloc(src->len + 1);
        memcpy(dest->chr, src->chr, src->len);
        dest->chr[src->len] = 0;
        dest->len = src->len;
    } else {
        dest->chr = (uint8_t*)"";
        dest->len = 0;
    }
}

void qbs_free(qbs* s) {
    if (!s || s == nothingstring || s->static_mem) return;
    if (s->chr && s->len > 0) free(s->chr);
    free(s);
}

intptr_t qbs_len(qbs* s) {
    return s ? s->len : 0;
}

qbs* qbs_add(qbs* s1, qbs* s2) {
    intptr_t l1 = qbs_len(s1);
    intptr_t l2 = qbs_len(s2);
    qbs* res = qbs_new(l1 + l2, 1);
    if (l1 > 0) memcpy(res->chr, s1->chr, l1);
    if (l2 > 0) memcpy(res->chr + l1, s2->chr, l2);
    return res;
}

qbs* qbs_ltrim(qbs* s) {
    if (!s || s->len == 0) return nothingstring;
    intptr_t i = 0;
    while (i < s->len && isspace(s->chr[i])) i++;
    if (i == s->len) return nothingstring;
    return qbs_new_txt_len((const char*)s->chr + i, s->len - i);
}

void qbs_print(qbs* s, int32_t newline) {
    if (s && s->len > 0) {
        fwrite(s->chr, 1, s->len, stdout);
    }
    if (newline) {
        putchar('\n');
    }
    fflush(stdout);
}

void makefit(qbs* s) { (void)s; }
void qbs_cleanup(qbs* base, int32_t limit) { (void)base; (void)limit; }

void sub__dest(int32_t d) { (void)d; }
void sub__source(int32_t s) { (void)s; }
int32_t func__console() { return 0; }
void evnt(int32_t id, int32_t event, const char* file) { (void)id; (void)event; (void)file; }
void sub_end() { exit(0); }
mem_block func__mem_at_offset(intptr_t offset, intptr_t size) { return { (void*)offset, size, 0, 1 }; }
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes) { (void)bytes; return blk ? (uint8_t*)blk->offset + off : nullptr; }

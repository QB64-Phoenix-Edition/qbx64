#pragma once

#include "qbx64.hpp"

namespace qbx64 {

// Legacy functions/variables in qbx64 namespace
extern uint32_t var_uint32_qbs_tmp_base;
extern uint32_t var_uint32_qbs_tmp_list_nexti;
extern int32_t var_int32_qbevent;

void makefit(const String& s);
void qbs_cleanup(uint32_t base, int32_t limit);
void __qb64pe_init_fixed(String* s, intptr_t len);
void __qb64pe_assign_fixed(String* target, intptr_t length, const String& source);
void __qb64pe_ensure_string_target(String* s);
void __qb64pe_ensure_fixed_string_target(String* s, intptr_t len);
void __qb64pe_free_string_range(String* s, intptr_t start, intptr_t count);
void __qb64pe_assign_string(String* target, const String& source);
void __qb64pe_init_string_array(String* s, intptr_t start, intptr_t count);

} // namespace qbx64

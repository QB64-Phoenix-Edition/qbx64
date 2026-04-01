#include "qbx64.hpp"

namespace qbx64 {

int32_t console = 0;
int32_t screen_hide_startup = 0;
int32_t asserts = 0;
int32_t vwatch = 0;

uint8_t* mem_static_pointer = nullptr;
uint8_t* mem_static = nullptr;
uint8_t* mem_static_limit = nullptr;
uint32_t cmem_sp = 0;
int32_t sub_gl_called = 0;
int32_t close_program = 0;
uint32_t r = 1;
int64_t exit_code = 0;
int32_t stop_program = 0;
int32_t new_error = 0;
// Note: error_handler_history is no longer used but kept for legacy linkage
String* error_handler_history = nullptr;
int32_t error_occurred = 0;
int32_t error_goto_line = 0;
int32_t error_handling = 0;
int32_t error_err = 0;
int32_t error_retry = 0;

// DataStore implementation
std::vector<std::any> DataStore::m_data;
intptr_t DataStore::m_index = 0;

void DataStore::Add(std::any value) {
    m_data.push_back(value);
}

void DataStore::Restore(intptr_t index) {
    m_index = index;
    if (m_index < 0) m_index = 0;
    if (m_index > (intptr_t)m_data.size()) m_index = static_cast<intptr_t>(m_data.size());
}

} // namespace qbx64

extern "C" void qbx_init_globals();
extern "C" void qbx_main();

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    TraceLog(LOG_INFO, "QBX64 Runtime Starting");
    qbx_init_globals();
    qbx_main();
    return 0;
}

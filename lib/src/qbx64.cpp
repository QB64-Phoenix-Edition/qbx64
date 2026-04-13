#include "qbx64.hpp"

namespace QBC {

    int32_t var_int32_console = 0;
    int32_t var_int32_screen_hide_startup = 0;
    int32_t var_int32_asserts = 0;
    int32_t var_int32_vwatch = 0;

    uint8_t *var_uint8_ptr_mem_static_pointer = nullptr;
    uint8_t *var_uint8_ptr_mem_static = nullptr;
    uint8_t *var_uint8_ptr_mem_static_limit = nullptr;
    uint32_t var_uint32_cmem_sp = 0;
    int32_t var_int32_sub_gl_called = 0;
    int32_t var_int32_close_program = 0;
    uint32_t var_uint32_r = 1;
    int64_t var_int64_exit_code = 0;
    int32_t var_int32_stop_program = 0;
    int32_t var_int32_new_error = 0;
    String var_string_error_handler_history = String();
    int32_t var_int32_error_occurred = 0;
    int32_t var_int32_error_goto_line = 0;
    int32_t var_int32_error_handling = 0;
    int32_t var_int32_error_err = 0;
    int32_t var_int32_error_retry = 0;
    int32_t var_int32_error_pending_handler = 0;

    // DataStore implementation
    std::vector<std::any> DataStore::m_data;
    intptr_t DataStore::m_index = 0;

    void DataStore::Add(std::any value) {
        m_data.push_back(value);
    }

    void DataStore::Restore(intptr_t index) {
        m_index = index;
        if (m_index < 0)
            m_index = 0;
        if (m_index > (intptr_t)m_data.size())
            m_index = static_cast<intptr_t>(m_data.size());
    }

} // namespace QBC

#ifdef QBX64_BUILD_STANDALONE_MAIN
extern "C" void qbx_init_globals();
extern "C" void qbx_main();

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    SetTraceLogLevel(LOG_WARNING);
    qbx_init_globals();
    qbx_main();
    return 0;
}
#endif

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
qbs* error_handler_history = nullptr;
int32_t error_occurred = 0;
int32_t error_goto_line = 0;
int32_t error_handling = 0;
int32_t error_err = 0;
int32_t error_retry = 0;

} // namespace qbx64

extern "C" void qbx_main();

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    qbx_main();
    return 0;
}

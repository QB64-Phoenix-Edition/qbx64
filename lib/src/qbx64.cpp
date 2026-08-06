#include "qbx64.hpp"
#include "../raylib/include/raylib.h"

namespace QBC {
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
    QBC::__qbc_argc = argc;
    QBC::__qbc_argv = argv;
    SetTraceLogLevel(LOG_WARNING);
    qbx_init_globals();
    qbx_main();
    return 0;
}
#endif

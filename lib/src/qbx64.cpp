#include "qbx64.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

#include <thread>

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

extern "C" void qbx_main();

int main(int argc, char *argv[]) {
    QBC::System::g_argc = argc;
    QBC::System::g_argv = argv;

    SetTraceLogLevel(LOG_WARNING);
    QBC::MainLoop::Initialize();

    std::thread programThread([]() {
        qbx_main();
        QBC::MainLoop::NotifyProgramFinished();
    });

    QBC::MainLoop::Run();
    programThread.join();

    return 0;
}

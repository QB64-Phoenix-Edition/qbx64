// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx.hpp"
#include "common/qbx_common.hpp"
#include "diagnostics/qbx_error.hpp"
#include "diagnostics/qbx_log.hpp"
#include "system/qbx_mainloop.hpp"
#include "system/qbx_system.hpp"

#include <thread>

namespace QBX {
    // DataStore implementation
    const char *DataStore::m_data = nullptr;
    const size_t *DataStore::m_offsets = nullptr;
    size_t DataStore::m_count = 0;
    size_t DataStore::m_index = 0;

    void DataStore::SetData(const char *data, const size_t *offsets, size_t count) {
        m_data = data;
        m_offsets = offsets;
        m_count = count;
        m_index = 0;
    }

    void DataStore::Restore(intptr_t index) {
        if (index < 0)
            index = 0;
        if (static_cast<size_t>(index) > m_count)
            index = static_cast<intptr_t>(m_count);
        m_index = static_cast<size_t>(index);
    }

    void DataStore::RaiseOutOfData() {
        Error::Raise(Error::Code::OutOfData);
    }
} // namespace QBX

void qbx_main();

int main(int argc, char *argv[]) {
    if (!QBX::Common::BindModules()) {
        return 1;
    }
    QBX::System::g_argc = argc;
    QBX::System::g_argv = argv;
    QBX::System::InitializeStartDirectory();

    QBX::Log::Initialize();
    QBX::Network::Initialize();
    QBX::MainLoop::Initialize();

    int32_t exitCode = 0;
    std::thread programThread([&exitCode]() {
        try {
            qbx_main();
        } catch (const QBX::System::EndException &e) {
            // SYSTEM / END requested graceful program termination.
            exitCode = e.exitCode;
        }
        QBX::MainLoop::NotifyProgramFinished();
    });

    QBX::MainLoop::Run();
    programThread.join();

    QBX::Network::Shutdown();
    QBX::Log::Shutdown();
    return exitCode;
}

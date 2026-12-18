// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_mainloop.hpp"

#include "audio/qbx_audio.hpp"
#include "console/qbx_console.hpp"
#include "graphics/qbx_graphics.hpp"
#include "input/qbx_input_state.hpp"
#include "qbx_system.hpp"
#include "window/qbx_window.hpp"

#include <chrono>
#include <cstdlib>
#include <thread>

namespace QBX {

    std::thread::id MainLoop::s_mainThreadId;
    std::mutex MainLoop::s_mutex;
    std::condition_variable MainLoop::s_cv;
    std::queue<std::function<void()>> MainLoop::s_queue;
    std::atomic<bool> MainLoop::s_programFinished(false);

    void MainLoop::Initialize() {
        s_mainThreadId = std::this_thread::get_id();
    }

    bool MainLoop::IsMainThread() {
        return std::this_thread::get_id() == s_mainThreadId;
    }

    void MainLoop::NotifyProgramFinished() {
        s_programFinished.store(true);
        s_cv.notify_all();
    }

    void MainLoop::Post(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_queue.push(std::move(task));
        }
        s_cv.notify_all();
    }

    void MainLoop::Run() {
        if (s_mainThreadId == std::thread::id()) {
            s_mainThreadId = std::this_thread::get_id();
        }

        while (true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(s_mutex);
                s_cv.wait_for(lock, std::chrono::milliseconds(16), [&] { return !s_queue.empty() || s_programFinished.load(); });

                if (!s_queue.empty()) {
                    task = std::move(s_queue.front());
                    s_queue.pop();
                }
            }

            if (task) {
                task();
            }

            if (Graphics::IsActive()) {
                // Pump window events so close/resize/input are observed.
                Window::PollEvents();
                Graphics::PollFileDrops();
                InputState::Poll();
                if (System::CheckExit()) {
                    if (Graphics::IsActive()) {
                        Graphics::Cleanup();
                    }
                    std::exit(0);
                }
            }

            if (Console::IsActive()) {
                Console::Poll();
            }

            Audio::Update();

            if (s_programFinished.load() && s_queue.empty()) {
                break;
            }
        }

        if (Graphics::IsActive()) {
            Graphics::Cleanup();
        }
    }

} // namespace QBX

// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "graphics/qbx_gl.hpp"
#include "graphics/qbx_graphics.hpp"
#include "input/qbx_input_state.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_system.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <thread>

#if defined(_WIN32)
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef NOGDI
#        define NOGDI
#    endif
#    include <windows.h>
#endif

namespace QBX {
    namespace System {

        void System(int32_t exitCode) {
            if (Gl::InSubGl()) {
                QBX::Error::Raise(QBX::Error::Code::EndSystemCalledWithinSubGLsScope);
                return;
            }
            Console::FlushLprint();
            throw EndException(exitCode);
        }

        void Stop() {
            System(0);
        }

        void End(int32_t exitCode) {
            if (Gl::InSubGl()) {
                QBX::Error::Raise(QBX::Error::Code::EndSystemCalledWithinSubGLsScope);
                return;
            }

            if (!Console::IsConsoleOnly() && Graphics::IsActive()) {
                Graphics::Dest(Graphics::GetDisplayHandle());
                int64_t y = Console::Height();
                if (y < 1) {
                    y = 25;
                }
                Graphics::ViewPrint(y, y);
                Console::Locate(y, 1);
                Console::Print("Press any key to continue", false);
                Graphics::SetAutoDisplay(true);
                Graphics::Present();
                Input::KeyClear(0);
                while (Input::KeyHit() == 0 && Input::Inkey().Length() == 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                    if (System::CheckExit()) {
                        break;
                    }
                }
            } else if (Console::IsConsoleOnly()) {
#if defined(_WIN32)
                std::cout << "\nPress any key to continue" << std::flush;
                HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
                if (hStdin != INVALID_HANDLE_VALUE && hStdin != nullptr) {
                    FlushConsoleInputBuffer(hStdin);
                    INPUT_RECORD record{};
                    DWORD read = 0;
                    while (ReadConsoleInputA(hStdin, &record, 1, &read) && read > 0) {
                        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
                            break;
                        }
                    }
                } else {
                    (void)std::fgetc(stdin);
                }
#else
                std::cout << "\nPress enter to continue" << std::flush;
                (void)std::fgetc(stdin);
#endif
            }

            // Unwind the program thread; the main loop will perform cleanup and
            // return from main() so atexit/global destructors run single-threaded.
            Console::FlushLprint();
            throw EndException(exitCode);
        }

    } // namespace System
} // namespace QBX

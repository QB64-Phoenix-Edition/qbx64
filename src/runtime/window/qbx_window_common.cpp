// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_window_common.hpp"
#include "qbx_window.hpp"

#include <array>
#include <atomic>
#include <utility>
#include <vector>

namespace QBX {
    namespace Window {
        namespace {

            std::atomic<int> g_fullscreenMode{0};
            std::atomic<int> g_fullscreenSmooth{0};
            std::atomic<int> g_allowFullscreenMode{3};   // Bitmask: 1 = _STRETCH, 2 = _SQUAREPIXELS, 3 = _ALL
            std::atomic<int> g_allowFullscreenSmooth{2}; // 0 = _OFF, 1 = _SMOOTH, 2 = _ALL

        } // namespace

        void Internal::RecordFullscreenState(int mode, int smooth) {
            g_fullscreenMode.store(mode);
            g_fullscreenSmooth.store((smooth != 0 && mode != 0) ? -1 : 0);
        }

        bool Internal::TryCycleFullscreen() {
            const int allowMode = g_allowFullscreenMode.load();
            if (allowMode == 0) {
                return false;
            }
            const int allowSmooth = g_allowFullscreenSmooth.load();

            static constexpr std::array<std::pair<int, int>, 4> kCandidates = {{
                {1, 0},
                {1, -1},
                {2, 0},
                {2, -1},
            }};

            std::vector<std::pair<int, int>> allowed;
            allowed.reserve(kCandidates.size());
            for (const auto &entry : kCandidates) {
                if ((allowMode & entry.first) == 0) {
                    continue;
                }
                if (allowSmooth == 0 && entry.second != 0) {
                    continue;
                }
                if (allowSmooth == 1 && entry.second == 0) {
                    continue;
                }
                allowed.push_back(entry);
            }

            if (allowed.empty()) {
                return false;
            }

            const int curMode = g_fullscreenMode.load();
            const int curSmooth = g_fullscreenSmooth.load();
            if (curMode == 0) {
                SetFullscreen(allowed.front().first, allowed.front().second);
                return true;
            }

            std::size_t idx = 0;
            bool found = false;
            for (std::size_t i = 0; i < allowed.size(); ++i) {
                if (allowed[i].first == curMode && allowed[i].second == curSmooth) {
                    idx = i;
                    found = true;
                    break;
                }
            }

            if (!found || idx + 1 >= allowed.size()) {
                SetFullscreen(0, 0);
            } else {
                SetFullscreen(allowed[idx + 1].first, allowed[idx + 1].second);
            }
            return true;
        }

        void SetAllowFullscreen(int mode, int smooth) {
            int sanitizedMode = 3;
            if (mode >= 0 && mode <= 3) {
                sanitizedMode = mode;
            }
            int sanitizedSmooth = 2;
            if (smooth >= 0 && smooth <= 2) {
                sanitizedSmooth = smooth;
            }
            g_allowFullscreenMode.store(sanitizedMode);
            g_allowFullscreenSmooth.store(sanitizedSmooth);
        }

        int GetFullscreen() {
            return g_fullscreenMode.load();
        }

        int GetFullscreenSmooth() {
            return g_fullscreenSmooth.load();
        }

    } // namespace Window
} // namespace QBX

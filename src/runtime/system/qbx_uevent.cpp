// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_uevent.hpp"
#include "qbx_timer.hpp"

#include <atomic>
#include <deque>
#include <mutex>
#include <queue>
#include <unordered_map>

namespace QBX {
    namespace UEvent {

        namespace {
            struct UEventSlot {
                UEventHandlerPtr handler = nullptr;
                State state = State::Off;
                int64_t pendingCount = 0;
                bool inHandler = false;
            };

            struct UEventManager {
                std::mutex mtx;
                std::unordered_map<int64_t, UEventSlot> slots;
                std::queue<int64_t> readyQueue;
                std::deque<int64_t> deferredQueue;
                State defaultState = State::Off;
            };

            UEventManager g_mgr;
            std::atomic<int64_t> g_pendingCount{0};

            void RebuildReadyQueueLocked() {
                std::queue<int64_t> newQueue;
                int64_t newCount = 0;
                while (!g_mgr.readyQueue.empty()) {
                    int64_t ch = g_mgr.readyQueue.front();
                    g_mgr.readyQueue.pop();
                    auto it = g_mgr.slots.find(ch);
                    if (it != g_mgr.slots.end() && it->second.state == State::On) {
                        newQueue.push(ch);
                        newCount++;
                    }
                }
                g_mgr.readyQueue = std::move(newQueue);
                g_pendingCount.store(newCount, std::memory_order_release);
            }
        } // namespace

        void Initialize() {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            g_mgr.slots.clear();
            std::queue<int64_t> empty;
            g_mgr.readyQueue.swap(empty);
            g_mgr.deferredQueue.clear();
            g_mgr.defaultState = State::Off;
            g_pendingCount.store(0, std::memory_order_release);
        }

        void SetHandlerAddress(int64_t channel, UEventHandlerPtr handler) {
            if (channel <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            auto &slot = g_mgr.slots[channel];
            slot.handler = handler;
            if (handler == nullptr) {
                slot.state = State::Off;
                slot.pendingCount = 0;
                slot.inHandler = false;
                std::erase(g_mgr.deferredQueue, channel);
                RebuildReadyQueueLocked();
            }
        }

        void On(int64_t channel) {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (channel == 0) {
                g_mgr.defaultState = State::On;
                for (auto &[ch, slot] : g_mgr.slots) {
                    slot.state = State::On;
                }
                auto it = g_mgr.deferredQueue.begin();
                while (it != g_mgr.deferredQueue.end()) {
                    int64_t ch = *it;
                    auto sit = g_mgr.slots.find(ch);
                    if (sit != g_mgr.slots.end() && sit->second.state == State::On && !sit->second.inHandler && sit->second.handler != nullptr) {
                        g_mgr.readyQueue.push(ch);
                        g_pendingCount.fetch_add(1, std::memory_order_release);
                        if (sit->second.pendingCount > 0) {
                            sit->second.pendingCount--;
                        }
                        it = g_mgr.deferredQueue.erase(it);
                    } else {
                        ++it;
                    }
                }
            } else {
                if (channel < 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
                auto &slot = g_mgr.slots[channel];
                slot.state = State::On;
                if (!slot.inHandler && slot.handler != nullptr) {
                    auto it = g_mgr.deferredQueue.begin();
                    while (it != g_mgr.deferredQueue.end()) {
                        if (*it == channel) {
                            g_mgr.readyQueue.push(channel);
                            g_pendingCount.fetch_add(1, std::memory_order_release);
                            if (slot.pendingCount > 0) {
                                slot.pendingCount--;
                            }
                            it = g_mgr.deferredQueue.erase(it);
                        } else {
                            ++it;
                        }
                    }
                }
            }
            Timer::EventTick = 2000;
            Timer::Manager().cv.notify_all();
        }

        void Off(int64_t channel) {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (channel == 0) {
                g_mgr.defaultState = State::Off;
                for (auto &[ch, slot] : g_mgr.slots) {
                    slot.state = State::Off;
                    slot.pendingCount = 0;
                }
                g_mgr.deferredQueue.clear();
                std::queue<int64_t> empty;
                g_mgr.readyQueue.swap(empty);
                g_pendingCount.store(0, std::memory_order_release);
            } else {
                if (channel < 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
                auto it = g_mgr.slots.find(channel);
                if (it != g_mgr.slots.end()) {
                    it->second.state = State::Off;
                    it->second.pendingCount = 0;
                    std::erase(g_mgr.deferredQueue, channel);
                    RebuildReadyQueueLocked();
                }
            }
        }

        void Stop(int64_t channel) {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            if (channel == 0) {
                g_mgr.defaultState = State::Stop;
                for (auto &[ch, slot] : g_mgr.slots) {
                    slot.state = State::Stop;
                }
            } else {
                if (channel < 0) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
                g_mgr.slots[channel].state = State::Stop;
            }
        }

        void Trigger(int64_t channel) {
            if (channel <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            auto it = g_mgr.slots.find(channel);
            if (it == g_mgr.slots.end()) {
                if (g_mgr.defaultState == State::Off) {
                    return;
                }
                g_mgr.slots[channel].state = g_mgr.defaultState;
                it = g_mgr.slots.find(channel);
            }

            auto &slot = it->second;
            if (slot.state == State::Off) {
                return;
            }
            if (slot.state == State::Stop || slot.inHandler || slot.handler == nullptr) {
                slot.pendingCount++;
                g_mgr.deferredQueue.push_back(channel);
                return;
            }

            g_mgr.readyQueue.push(channel);
            g_pendingCount.fetch_add(1, std::memory_order_release);
            Timer::EventTick = 2000;
            Timer::Manager().cv.notify_all();
        }

        Invocation TryFire() {
            if (g_pendingCount.load(std::memory_order_relaxed) <= 0) {
                return {};
            }
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            while (!g_mgr.readyQueue.empty()) {
                int64_t ch = g_mgr.readyQueue.front();
                g_mgr.readyQueue.pop();
                g_pendingCount.fetch_sub(1, std::memory_order_release);

                auto it = g_mgr.slots.find(ch);
                if (it != g_mgr.slots.end() && it->second.state == State::On && !it->second.inHandler && it->second.handler != nullptr) {
                    it->second.inHandler = true;
                    return {it->second.handler, ch};
                }
            }
            return {};
        }

        void EndHandler(int64_t channel) {
            std::lock_guard<std::mutex> lock(g_mgr.mtx);
            auto it = g_mgr.slots.find(channel);
            if (it != g_mgr.slots.end()) {
                it->second.inHandler = false;
                if (it->second.state == State::On && it->second.handler != nullptr) {
                    auto qit = g_mgr.deferredQueue.begin();
                    while (qit != g_mgr.deferredQueue.end()) {
                        if (*qit == channel) {
                            g_mgr.readyQueue.push(channel);
                            g_pendingCount.fetch_add(1, std::memory_order_release);
                            if (it->second.pendingCount > 0) {
                                it->second.pendingCount--;
                            }
                            qit = g_mgr.deferredQueue.erase(qit);
                        } else {
                            ++qit;
                        }
                    }
                    Timer::EventTick = 2000;
                    Timer::Manager().cv.notify_all();
                }
            }
        }

        bool HasPending() {
            return g_pendingCount.load(std::memory_order_relaxed) > 0;
        }

    } // namespace UEvent
} // namespace QBX

extern "C" {
void SetUEvent(int64_t channel) {
    QBX::UEvent::Trigger(channel);
}

void QBX_SetUEvent(int64_t channel) {
    QBX::UEvent::Trigger(channel);
}
}

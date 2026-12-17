// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "system/qbx_mainloop.hpp"
#include "string/qbx_string.hpp"
#include "window/qbx_window.hpp"

#include <string>
#include <vector>

namespace QBX {

    namespace {

        void ApplyAcceptFileDrop(bool enabled) {
            if (!Graphics::IsActive() || !Window::IsInitialized()) {
                return;
            }
            if (MainLoop::IsMainThread()) {
                Window::SetAcceptFileDrop(enabled);
            } else {
                MainLoop::RunOnMainThread([enabled]() {
                    if (Window::IsInitialized()) {
                        Window::SetAcceptFileDrop(enabled);
                    }
                });
            }
        }

    } // namespace

    void GraphicsContext::AcceptFileDrop(bool enabled) {
        m_acceptFileDrop.store(enabled);
        ApplyAcceptFileDrop(enabled);
    }

    void GraphicsContext::PollFileDrops() {
        if (!m_acceptFileDrop.load() || !Window::IsInitialized()) {
            return;
        }
        std::vector<std::string> newlyDropped = Window::TakeDroppedFiles();
        if (newlyDropped.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(m_dropMutex);
        for (std::string &path : newlyDropped) {
            m_droppedFiles.push_back(std::move(path));
        }
    }

    int64_t GraphicsContext::TotalDroppedFiles() const {
        std::lock_guard<std::mutex> lock(m_dropMutex);
        return static_cast<int64_t>(m_droppedFiles.size());
    }

    std::string GraphicsContext::DroppedFile(int64_t index) const {
        std::lock_guard<std::mutex> lock(m_dropMutex);
        if (index < 0 || index >= static_cast<int64_t>(m_droppedFiles.size())) {
            return "";
        }
        return m_droppedFiles[static_cast<std::size_t>(index)];
    }

    void GraphicsContext::FinishDrop() {
        std::lock_guard<std::mutex> lock(m_dropMutex);
        m_droppedFiles.clear();
    }

    void Graphics::AcceptFileDrop(bool enabled) {
        GraphicsContext::Instance().AcceptFileDrop(enabled);
    }

    void Graphics::PollFileDrops() {
        GraphicsContext::Instance().PollFileDrops();
    }

    int64_t Graphics::TotalDroppedFiles() {
        return GraphicsContext::Instance().TotalDroppedFiles();
    }

    DString Graphics::DroppedFile(int64_t index) {
        return DString(GraphicsContext::Instance().DroppedFile(index));
    }

    void Graphics::FinishDrop() {
        GraphicsContext::Instance().FinishDrop();
    }

} // namespace QBX

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_string.hpp"
#include "window/qbx_window.hpp"

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    define NOGDI
#    include <windows.h>

#    include <shellapi.h>
#endif

namespace QBX {

    namespace {

        void ApplyAcceptFileDrop(bool enabled) {
#ifdef _WIN32
            if (Window::IsInitialized()) {
                void *handle = Window::GetHandle();
                if (handle != nullptr) {
                    DragAcceptFiles(reinterpret_cast<HWND>(handle), enabled ? TRUE : FALSE);
                }
            }
#else
            (void)enabled;
#endif
        }

    } // namespace

    void GraphicsContext::AcceptFileDrop(bool enabled) {
        m_acceptFileDrop.store(enabled);
        ApplyAcceptFileDrop(enabled);
    }

    void GraphicsContext::PollFileDrops() {
        if (!m_acceptFileDrop.load()) {
            return;
        }
        // Native file-drop events are not yet implemented for the X11 backend.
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

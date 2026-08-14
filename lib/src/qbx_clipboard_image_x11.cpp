// Linux X11 image clipboard helper for _CLIPBOARDIMAGE (statement).
// Derived from the "clip" clipboard library by David Capello (MIT).
//
// This is a minimal X11 selection owner that serves the clipboard image as
// "image/png" (encoded by stb_image_write). It also responds to
// TARGETS, SAVE_TARGETS, and MULTIPLE requests in a background thread.

#include "qbx_clipboard_image.hpp"
#include "qbx_color.hpp"

#include "../external/raylib/include/raylib.h"
#include "graphics/stb/stb_image.h"
#include "graphics/stb/stb_image_write.h"

#ifdef __linux__

#include <xcb/xcb.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace QBX {
    namespace System {
        namespace detail {

            namespace {

                class X11Clipboard {
                  public:
                    X11Clipboard() : m_exit(false), m_connection(nullptr), m_window(0) {
                        m_connection = xcb_connect(nullptr, nullptr);
                        if (m_connection == nullptr || xcb_connection_has_error(m_connection)) {
                            if (m_connection) {
                                xcb_disconnect(m_connection);
                                m_connection = nullptr;
                            }
                            return;
                        }

                        const xcb_setup_t *setup = xcb_get_setup(m_connection);
                        if (setup == nullptr) {
                            xcb_disconnect(m_connection);
                            m_connection = nullptr;
                            return;
                        }

                        xcb_screen_t *screen = xcb_setup_roots_iterator(setup).data;
                        if (screen == nullptr) {
                            xcb_disconnect(m_connection);
                            m_connection = nullptr;
                            return;
                        }

                        uint32_t eventMask =
                            XCB_EVENT_MASK_PROPERTY_CHANGE |
                            XCB_EVENT_MASK_STRUCTURE_NOTIFY;

                        m_window = xcb_generate_id(m_connection);
                        xcb_create_window(m_connection,
                                          0,
                                          m_window,
                                          screen->root,
                                          0, 0, 1, 1, 0,
                                          XCB_WINDOW_CLASS_INPUT_OUTPUT,
                                          screen->root_visual,
                                          XCB_CW_EVENT_MASK,
                                          &eventMask);
                        xcb_flush(m_connection);

                        m_thread = std::thread([this] { process_x11_events(); });
                    }

                    ~X11Clipboard() {
                        m_exit.store(true);
                        if (m_connection != nullptr && m_window != 0) {
                            xcb_destroy_window(m_connection, m_window);
                            xcb_flush(m_connection);
                        }
                        if (m_thread.joinable()) {
                            m_thread.join();
                        }
                        if (m_connection != nullptr) {
                            xcb_disconnect(m_connection);
                        }
                    }

                    X11Clipboard(const X11Clipboard &) = delete;
                    X11Clipboard &operator=(const X11Clipboard &) = delete;

                    bool SetImage(const std::vector<uint8_t> &pngData) {
                        if (m_connection == nullptr || m_window == 0 || pngData.empty()) {
                            return false;
                        }

                        std::lock_guard<std::mutex> lock(m_mutex);

                        const xcb_atom_t pngAtom = get_atom(MIME_IMAGE_PNG);
                        if (pngAtom == XCB_ATOM_NONE) {
                            return false;
                        }

                        m_data[pngAtom] = std::make_shared<std::vector<uint8_t>>(pngData);

                        if (!set_x11_selection_owner()) {
                            return false;
                        }

                        xcb_flush(m_connection);
                        return true;
                    }

                    static X11Clipboard &Instance() {
                        static X11Clipboard instance;
                        return instance;
                    }

                    // Store UTF-8 text on the clipboard and become the CLIPBOARD
                    // owner. The text is served as UTF8_STRING, STRING, TEXT, and
                    // COMPOUND_TEXT targets.
                    bool SetText(const std::string &text) {
                        if (m_connection == nullptr || m_window == 0) {
                            return false;
                        }

                        std::lock_guard<std::mutex> lock(m_mutex);

                        if (!set_x11_selection_owner()) {
                            return false;
                        }

                        auto data = std::make_shared<std::vector<uint8_t>>(text.begin(), text.end());
                        m_data[get_atom(UTF8_STRING)] = data;
                        m_data[get_atom(STRING)] = data;
                        m_data[get_atom(TEXT)] = data;
                        m_data[get_atom(COMPOUND_TEXT)] = data;

                        xcb_flush(m_connection);
                        return true;
                    }

                  private:
                    enum CommonAtom {
                        ATOM,
                        INCR,
                        TARGETS,
                        CLIPBOARD,
                        UTF8_STRING,
                        STRING,
                        TEXT,
                        COMPOUND_TEXT,
                        MIME_IMAGE_PNG,
                        SAVE_TARGETS,
                        MULTIPLE,
                        ATOM_PAIR,
                        CLIPBOARD_MANAGER,
                    };

                    static constexpr const char *kCommonAtomNames[] = {
                        "ATOM",
                        "INCR",
                        "TARGETS",
                        "CLIPBOARD",
                        "UTF8_STRING",
                        "STRING",
                        "TEXT",
                        "COMPOUND_TEXT",
                        "image/png",
                        "SAVE_TARGETS",
                        "MULTIPLE",
                        "ATOM_PAIR",
                        "CLIPBOARD_MANAGER"};

                    void process_x11_events() {
                        bool stop = false;
                        xcb_generic_event_t *event = nullptr;

                        while (!stop && !m_exit.load() &&
                               (event = xcb_wait_for_event(m_connection)) != nullptr) {
                            int type = event->response_type & ~0x80;

                            switch (type) {
                                case XCB_DESTROY_NOTIFY:
                                    stop = true;
                                    break;

                                case XCB_SELECTION_CLEAR:
                                    handle_selection_clear_event(
                                        reinterpret_cast<xcb_selection_clear_event_t *>(event));
                                    break;

                                case XCB_SELECTION_REQUEST:
                                    handle_selection_request_event(
                                        reinterpret_cast<xcb_selection_request_event_t *>(event));
                                    break;
                            }

                            std::free(event);
                            event = nullptr;
                        }
                    }

                    void handle_selection_clear_event(xcb_selection_clear_event_t *event) {
                        if (event->selection == get_atom(CLIPBOARD)) {
                            std::lock_guard<std::mutex> lock(m_mutex);
                            m_data.clear();
                        }
                    }

                    void handle_selection_request_event(xcb_selection_request_event_t *event) {
                        std::lock_guard<std::mutex> lock(m_mutex);

                        bool handled = false;

                        if (event->target == get_atom(TARGETS)) {
                            handled = set_targets_property(event->requestor, event->property);
                        } else if (event->target == get_atom(SAVE_TARGETS)) {
                            handled = true; // Nothing to do.
                        } else if (event->target == get_atom(MULTIPLE)) {
                            handled = handle_multiple_request(event->requestor, event->property);
                        } else {
                            handled = set_requestor_property_with_clipboard_content(
                                event->requestor, event->property, event->target);
                        }

                        xcb_selection_notify_event_t notify;
                        notify.response_type = XCB_SELECTION_NOTIFY;
                        notify.pad0 = 0;
                        notify.sequence = 0;
                        notify.time = event->time;
                        notify.requestor = event->requestor;
                        notify.selection = event->selection;
                        notify.target = event->target;
                        notify.property = handled ? event->property : static_cast<xcb_atom_t>(0);

                        xcb_send_event(m_connection,
                                       false,
                                       event->requestor,
                                       XCB_EVENT_MASK_NO_EVENT,
                                       reinterpret_cast<const char *>(&notify));

                        xcb_flush(m_connection);
                    }

                    bool set_targets_property(xcb_window_t requestor,
                                              xcb_atom_t property) {
                        std::vector<xcb_atom_t> targets;
                        targets.push_back(get_atom(TARGETS));
                        targets.push_back(get_atom(SAVE_TARGETS));
                        targets.push_back(get_atom(MULTIPLE));

                        const xcb_atom_t pngAtom = get_atom(MIME_IMAGE_PNG);
                        auto it = m_data.find(pngAtom);
                        if (it != m_data.end() && it->second && !it->second->empty()) {
                            targets.push_back(pngAtom);
                        }

                        xcb_change_property(m_connection,
                                          XCB_PROP_MODE_REPLACE,
                                          requestor,
                                          property,
                                          get_atom(ATOM),
                                          8 * sizeof(xcb_atom_t),
                                          static_cast<uint32_t>(targets.size()),
                                          targets.data());
                        return true;
                    }

                    bool handle_multiple_request(xcb_window_t requestor,
                                                 xcb_atom_t property) {
                        xcb_get_property_reply_t *reply =
                            get_and_delete_property(requestor, property, get_atom(ATOM_PAIR));
                        if (reply == nullptr) {
                            return false;
                        }

                        bool allOk = true;
                        const int pairCount =
                            xcb_get_property_value_length(reply) /
                            static_cast<int>(sizeof(xcb_atom_t) * 2);

                        xcb_atom_t *pairs =
                            static_cast<xcb_atom_t *>(xcb_get_property_value(reply));

                        for (int i = 0; i < pairCount; ++i) {
                            xcb_atom_t target = pairs[i * 2 + 0];
                            xcb_atom_t prop = pairs[i * 2 + 1];

                            if (!set_requestor_property_with_clipboard_content(
                                    requestor, prop, target)) {
                                allOk = false;
                                xcb_change_property(m_connection,
                                                    XCB_PROP_MODE_REPLACE,
                                                    requestor,
                                                    prop,
                                                    XCB_ATOM_NONE,
                                                    0, 0, nullptr);
                            }
                        }

                        std::free(reply);
                        return allOk;
                    }

                    bool set_requestor_property_with_clipboard_content(
                        xcb_window_t requestor,
                        xcb_atom_t property,
                        xcb_atom_t target) {
                        auto it = m_data.find(target);
                        if (it == m_data.end() || !it->second || it->second->empty()) {
                            return false;
                        }

                        const std::vector<uint8_t> &data = *(it->second);
                        xcb_change_property(m_connection,
                                            XCB_PROP_MODE_REPLACE,
                                            requestor,
                                            property,
                                            target,
                                            8,
                                            static_cast<uint32_t>(data.size()),
                                            data.data());
                        return true;
                    }

                    xcb_get_property_reply_t *get_and_delete_property(
                        xcb_window_t window,
                        xcb_atom_t property,
                        xcb_atom_t atom,
                        bool delete_prop = true) {
                        xcb_get_property_cookie_t cookie =
                            xcb_get_property(m_connection,
                                           static_cast<uint8_t>(delete_prop ? 1 : 0),
                                           window,
                                           property,
                                           atom,
                                           0, 0x1fffffff);

                        xcb_generic_error_t *err = nullptr;
                        xcb_get_property_reply_t *reply =
                            xcb_get_property_reply(m_connection, cookie, &err);
                        if (err) {
                            std::free(err);
                        }
                        return reply;
                    }

                    xcb_atom_t get_atom(const char *name) const {
                        auto it = m_atoms.find(name);
                        if (it != m_atoms.end()) {
                            return it->second;
                        }

                        xcb_intern_atom_cookie_t cookie =
                            xcb_intern_atom(m_connection, 0,
                                            static_cast<uint16_t>(std::strlen(name)), name);

                        xcb_intern_atom_reply_t *reply =
                            xcb_intern_atom_reply(m_connection, cookie, nullptr);
                        if (reply == nullptr) {
                            return XCB_ATOM_NONE;
                        }

                        xcb_atom_t atom = reply->atom;
                        std::free(reply);

                        m_atoms[name] = atom;
                        return atom;
                    }

                    xcb_atom_t get_atom(CommonAtom i) const {
                        if (m_commonAtoms.empty()) {
                            const int count = sizeof(kCommonAtomNames) / sizeof(kCommonAtomNames[0]);
                            m_commonAtoms.resize(count, XCB_ATOM_NONE);

                            std::vector<xcb_intern_atom_cookie_t> cookies(count);
                            for (int j = 0; j < count; ++j) {
                                auto it = m_atoms.find(kCommonAtomNames[j]);
                                if (it != m_atoms.end()) {
                                    m_commonAtoms[j] = it->second;
                                } else {
                                    cookies[j] = xcb_intern_atom(
                                        m_connection, 0,
                                        static_cast<uint16_t>(std::strlen(kCommonAtomNames[j])),
                                        kCommonAtomNames[j]);
                                }
                            }

                            for (int j = 0; j < count; ++j) {
                                if (m_commonAtoms[j] != XCB_ATOM_NONE) {
                                    continue;
                                }
                                xcb_intern_atom_reply_t *reply =
                                    xcb_intern_atom_reply(m_connection, cookies[j], nullptr);
                                if (reply) {
                                    m_commonAtoms[j] = reply->atom;
                                    m_atoms[kCommonAtomNames[j]] = reply->atom;
                                    std::free(reply);
                                }
                            }
                        }
                        return m_commonAtoms[static_cast<std::size_t>(i)];
                    }

                    bool set_x11_selection_owner() const {
                        xcb_void_cookie_t cookie =
                            xcb_set_selection_owner_checked(m_connection,
                                                            m_window,
                                                            get_atom(CLIPBOARD),
                                                            XCB_CURRENT_TIME);
                        xcb_generic_error_t *err = xcb_request_check(m_connection, cookie);
                        if (err) {
                            std::free(err);
                            return false;
                        }
                        return true;
                    }

                    std::atomic<bool> m_exit;
                    xcb_connection_t *m_connection;
                    xcb_window_t m_window;
                    std::thread m_thread;
                    mutable std::mutex m_mutex;
                    mutable std::map<std::string, xcb_atom_t> m_atoms;
                    mutable std::vector<xcb_atom_t> m_commonAtoms;
                    std::map<xcb_atom_t, std::shared_ptr<std::vector<uint8_t>>> m_data;
                };

                constexpr const char *X11Clipboard::kCommonAtomNames[];

            } // namespace

            namespace {

                xcb_atom_t intern_atom(xcb_connection_t *connection, const char *name) {
                    if (connection == nullptr || name == nullptr) {
                        return XCB_ATOM_NONE;
                    }
                    xcb_intern_atom_cookie_t cookie =
                        xcb_intern_atom(connection, 0, static_cast<uint16_t>(std::strlen(name)), name);
                    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(connection, cookie, nullptr);
                    if (reply == nullptr) {
                        return XCB_ATOM_NONE;
                    }
                    xcb_atom_t atom = reply->atom;
                    std::free(reply);
                    return atom;
                }

                xcb_window_t create_event_window(xcb_connection_t *connection) {
                    if (connection == nullptr) {
                        return 0;
                    }
                    const xcb_setup_t *setup = xcb_get_setup(connection);
                    if (setup == nullptr) {
                        return 0;
                    }
                    xcb_screen_t *screen = xcb_setup_roots_iterator(setup).data;
                    if (screen == nullptr) {
                        return 0;
                    }

                    uint32_t eventMask = XCB_EVENT_MASK_PROPERTY_CHANGE | XCB_EVENT_MASK_STRUCTURE_NOTIFY;
                    xcb_window_t window = xcb_generate_id(connection);
                    xcb_create_window(connection,
                                      0,
                                      window,
                                      screen->root,
                                      0, 0, 1, 1, 0,
                                      XCB_WINDOW_CLASS_INPUT_OUTPUT,
                                      screen->root_visual,
                                      XCB_CW_EVENT_MASK,
                                      &eventMask);
                    xcb_flush(connection);
                    return window;
                }

                xcb_get_property_reply_t *get_and_delete_property(
                    xcb_connection_t *connection,
                    xcb_window_t window,
                    xcb_atom_t property,
                    xcb_atom_t type) {
                    xcb_get_property_cookie_t cookie =
                        xcb_get_property(connection, 1, window, property, type, 0, 0x1fffffff);
                    xcb_generic_error_t *err = nullptr;
                    xcb_get_property_reply_t *reply = xcb_get_property_reply(connection, cookie, &err);
                    if (err) {
                        std::free(err);
                    }
                    return reply;
                }

                // Read a selection target from the CLIPBOARD owner. Handles both
                // non-INCR and INCR transfers. Returns the raw bytes on success.
                std::vector<uint8_t> request_selection_data(
                    xcb_connection_t *connection,
                    xcb_window_t window,
                    xcb_atom_t clipboardAtom,
                    xcb_atom_t targetAtom,
                    xcb_atom_t propertyAtom,
                    xcb_atom_t incrAtom) {
                    xcb_convert_selection(connection,
                                          window,
                                          clipboardAtom,
                                          targetAtom,
                                          propertyAtom,
                                          XCB_CURRENT_TIME);
                    xcb_flush(connection);

                    bool inIncr = false;
                    std::vector<uint8_t> result;

                    while (true) {
                        xcb_generic_event_t *event = xcb_wait_for_event(connection);
                        if (event == nullptr) {
                            break;
                        }

                        int type = event->response_type & ~0x80;
                        bool done = false;

                        if (type == XCB_SELECTION_NOTIFY) {
                            auto *notify = reinterpret_cast<xcb_selection_notify_event_t *>(event);
                            if (notify->selection == clipboardAtom && notify->target == targetAtom) {
                                if (notify->property == XCB_ATOM_NONE) {
                                    // Owner does not support this target.
                                    done = true;
                                } else {
                                    xcb_get_property_reply_t *reply =
                                        get_and_delete_property(connection, window, notify->property, XCB_ATOM_ANY);
                                    if (reply != nullptr) {
                                        xcb_atom_t replyType = reply->type;
                                        int replyFormat = reply->format;
                                        int replyLen = xcb_get_property_value_length(reply);

                                        if (replyType == incrAtom && replyFormat == 32 && replyLen >= 4) {
                                            // INCR transfer: total size is in first 4 bytes.
                                            inIncr = true;
                                            result.clear();
                                        } else if (replyLen > 0) {
                                            const uint8_t *bytes = static_cast<const uint8_t *>(xcb_get_property_value(reply));
                                            result.insert(result.end(), bytes, bytes + replyLen);
                                            done = true;
                                        } else {
                                            done = true;
                                        }
                                        std::free(reply);
                                    } else {
                                        done = true;
                                    }
                                }
                            }
                        } else if (type == XCB_PROPERTY_NOTIFY && inIncr) {
                            auto *prop = reinterpret_cast<xcb_property_notify_event_t *>(event);
                            if (prop->atom == propertyAtom && prop->state == XCB_PROPERTY_NEW_VALUE) {
                                xcb_get_property_reply_t *reply =
                                    get_and_delete_property(connection, window, propertyAtom, XCB_ATOM_ANY);
                                if (reply != nullptr) {
                                    int replyLen = xcb_get_property_value_length(reply);
                                    if (replyLen > 0) {
                                        const uint8_t *bytes = static_cast<const uint8_t *>(xcb_get_property_value(reply));
                                        result.insert(result.end(), bytes, bytes + replyLen);
                                    } else {
                                        done = true;
                                    }
                                    std::free(reply);
                                } else {
                                    done = true;
                                }
                            }
                        } else if (type == XCB_DESTROY_NOTIFY) {
                            done = true;
                        }

                        std::free(event);
                        if (done) {
                            break;
                        }
                    }

                    return result;
                }

            } // namespace

            std::string GetClipboardTextNative() {
                xcb_connection_t *connection = xcb_connect(nullptr, nullptr);
                if (connection == nullptr || xcb_connection_has_error(connection)) {
                    if (connection) {
                        xcb_disconnect(connection);
                    }
                    return {};
                }

                xcb_window_t window = create_event_window(connection);
                if (window == 0) {
                    xcb_disconnect(connection);
                    return {};
                }

                const xcb_atom_t clipboardAtom = intern_atom(connection, "CLIPBOARD");
                const xcb_atom_t propertyAtom = intern_atom(connection, "_QBX_CLIPBOARD_DATA");
                const xcb_atom_t incrAtom = intern_atom(connection, "INCR");

                if (clipboardAtom == XCB_ATOM_NONE || propertyAtom == XCB_ATOM_NONE) {
                    xcb_destroy_window(connection, window);
                    xcb_disconnect(connection);
                    return {};
                }

                const char *targets[] = {"UTF8_STRING", "STRING", "TEXT"};
                std::string text;

                for (const char *targetName : targets) {
                    const xcb_atom_t targetAtom = intern_atom(connection, targetName);
                    if (targetAtom == XCB_ATOM_NONE) {
                        continue;
                    }

                    std::vector<uint8_t> data = request_selection_data(
                        connection, window, clipboardAtom, targetAtom, propertyAtom, incrAtom);
                    if (!data.empty()) {
                        text.assign(reinterpret_cast<const char *>(data.data()), data.size());
                        break;
                    }
                }

                xcb_destroy_window(connection, window);
                xcb_disconnect(connection);
                return text;
            }

            bool SetClipboardTextNative(const std::string &text) {
                return X11Clipboard::Instance().SetText(text);
            }

            Image GetClipboardImageNative() {
                xcb_connection_t *connection = xcb_connect(nullptr, nullptr);
                if (connection == nullptr || xcb_connection_has_error(connection)) {
                    if (connection) {
                        xcb_disconnect(connection);
                    }
                    return Image{};
                }

                xcb_window_t window = create_event_window(connection);
                if (window == 0) {
                    xcb_disconnect(connection);
                    return Image{};
                }

                const xcb_atom_t clipboardAtom = intern_atom(connection, "CLIPBOARD");
                const xcb_atom_t propertyAtom = intern_atom(connection, "_QBX_CLIPBOARD_IMAGE");
                const xcb_atom_t incrAtom = intern_atom(connection, "INCR");
                const xcb_atom_t pngAtom = intern_atom(connection, "image/png");

                if (clipboardAtom == XCB_ATOM_NONE || propertyAtom == XCB_ATOM_NONE || pngAtom == XCB_ATOM_NONE) {
                    xcb_destroy_window(connection, window);
                    xcb_disconnect(connection);
                    return Image{};
                }

                std::vector<uint8_t> pngData = request_selection_data(
                    connection, window, clipboardAtom, pngAtom, propertyAtom, incrAtom);

                xcb_destroy_window(connection, window);
                xcb_disconnect(connection);

                if (pngData.empty()) {
                    return Image{};
                }

                int width = 0;
                int height = 0;
                unsigned char *pixels = stbi_load_from_memory(
                    pngData.data(), static_cast<int>(pngData.size()), &width, &height, nullptr, 4);
                if (pixels == nullptr) {
                    return Image{};
                }

                Image img{};
                img.data = pixels;
                img.width = width;
                img.height = height;
                img.mipmaps = 1;
                img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                return img;
            }

            bool SetClipboardImageNative(Image image) {
                if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
                    if (image.data != nullptr) {
                        std::free(image.data);
                        image.data = nullptr;
                    }
                    return false;
                }

                ImageSwapRedBlue(image); // BGRA -> RGBA for PNG export.

                struct PngBuffer {
                    std::vector<uint8_t> data;
                } pngBuffer;
                const auto pngWriteCallback = [](void *context, void *data, int size) {
                    auto *buffer = static_cast<PngBuffer *>(context);
                    const auto *bytes = static_cast<const uint8_t *>(data);
                    buffer->data.insert(buffer->data.end(), bytes, bytes + size);
                };

                const bool encoded =
                    (stbi_write_png_to_func(pngWriteCallback, &pngBuffer, image.width, image.height, 4, image.data, image.width * 4) != 0);
                std::free(image.data);
                image.data = nullptr;

                if (!encoded || pngBuffer.data.empty()) {
                    return false;
                }

                return X11Clipboard::Instance().SetImage(pngBuffer.data);
            }

        } // namespace detail
    } // namespace System
} // namespace QBX

#endif // __linux__

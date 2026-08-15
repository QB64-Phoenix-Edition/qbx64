#include "../qbx_gui.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#if defined(QBX_GUI_GTK3)
#include <gtk/gtk.h>
#elif defined(_WIN32)
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <mmsystem.h>
#undef MessageBox
#endif

// macOS provides its own Objective-C++ implementation in lib/src/qbx_gui_mac.mm.
#if !defined(__APPLE__)

namespace QBX {

    namespace {

#if defined(QBX_GUI_GTK3) || defined(_WIN32)
        const char *StringOrEmpty(const DString &s) {
            return s.Length() > 0 ? s.Data() : "";
        }

        std::string ToLower(std::string_view s) {
            std::string out(s);
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
#endif

#if defined(QBX_GUI_GTK3) || defined(_WIN32)
        std::vector<std::string> SplitPatterns(const DString &patterns) {
            std::vector<std::string> result;
            std::string_view sv = patterns;
            std::size_t start = 0;
            while (start <= sv.size()) {
                std::size_t pos = sv.find('|', start);
                if (pos == std::string_view::npos) {
                    result.emplace_back(sv.substr(start));
                    break;
                }
                result.emplace_back(sv.substr(start, pos - start));
                start = pos + 1;
            }
            return result;
        }
#endif

#if defined(QBX_GUI_GTK3)

        void FlushGtkEvents() {
            while (gtk_events_pending()) {
                gtk_main_iteration();
            }
        }

        bool EnsureGtk() {
            static bool initialized = false;
            static bool ok = false;
            if (!initialized) {
                ok = gtk_init_check(nullptr, nullptr) != FALSE;
                initialized = true;
            }
            return ok;
        }

        GtkMessageType MapIconType(const std::string &icon) {
            if (icon == "warning") return GTK_MESSAGE_WARNING;
            if (icon == "error") return GTK_MESSAGE_ERROR;
            if (icon == "question") return GTK_MESSAGE_QUESTION;
            return GTK_MESSAGE_INFO;
        }

#endif

#if defined(_WIN32)

        std::wstring Utf8ToWide(const char *text) {
            if (!text || !text[0]) {
                return std::wstring();
            }
            int size = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
            if (size <= 0) {
                return std::wstring();
            }
            std::wstring result(static_cast<std::size_t>(size - 1), 0);
            MultiByteToWideChar(CP_UTF8, 0, text, -1, result.data(), size);
            return result;
        }

        struct InputBoxState {
            const char *title = "";
            const char *message = "";
            const char *defaultText = "";
            std::string result;
            bool ok = false;
            HWND hEdit = nullptr;
        };

        LRESULT CALLBACK InputBoxWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
            InputBoxState *state = reinterpret_cast<InputBoxState *>(GetWindowLongPtrA(hWnd, GWLP_USERDATA));

            switch (msg) {
            case WM_CREATE: {
                LPCREATESTRUCTA cs = reinterpret_cast<LPCREATESTRUCTA>(lParam);
                state = reinterpret_cast<InputBoxState *>(cs->lpCreateParams);
                SetWindowLongPtrA(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));

                HINSTANCE hInst = cs->hInstance;
                CreateWindowA("STATIC", state->message,
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              10, 10, 280, 40, hWnd, nullptr, hInst, nullptr);
                state->hEdit = CreateWindowA("EDIT", state->defaultText,
                                             WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP,
                                             10, 60, 280, 24, hWnd, reinterpret_cast<HMENU>(100), hInst, nullptr);
                CreateWindowA("BUTTON", "OK",
                              WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                              60, 100, 80, 26, hWnd, reinterpret_cast<HMENU>(IDOK), hInst, nullptr);
                CreateWindowA("BUTTON", "Cancel",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                              160, 100, 80, 26, hWnd, reinterpret_cast<HMENU>(IDCANCEL), hInst, nullptr);
                SetFocus(state->hEdit);
                return 0;
            }
            case WM_COMMAND:
                if (LOWORD(wParam) == IDOK) {
                    int len = GetWindowTextLengthA(state->hEdit);
                    state->result.resize(static_cast<std::size_t>(len));
                    if (len > 0) {
                        GetWindowTextA(state->hEdit, state->result.data(), len + 1);
                    }
                    state->ok = true;
                    DestroyWindow(hWnd);
                } else if (LOWORD(wParam) == IDCANCEL) {
                    DestroyWindow(hWnd);
                }
                return 0;
            case WM_CLOSE:
                DestroyWindow(hWnd);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcA(hWnd, msg, wParam, lParam);
            }
        }

#endif

    } // namespace

    namespace Gui {

        void Beep() {
#if defined(_WIN32)
            MessageBeep(MB_OK);
#else
            std::printf("\a");
#endif
        }

        void NotifyPopup(const DString &title, const DString &message, const DString &iconType) {
            // Non-blocking notification. On Linux without a D-Bus notification path,
            // there is no universally available non-blocking OS API, so this is a no-op.
            (void)title;
            (void)message;
            (void)iconType;
        }

        int32_t MessageBox(const DString &title, const DString &message, const DString &dialogType, const DString &iconType, int32_t defaultButton) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return 0;
            }

            std::string type = ToLower(dialogType);
            std::string icon = ToLower(iconType);
            if (type.empty()) {
                type = "ok";
            }
            if (icon.empty()) {
                icon = "info";
            }

            bool isYesNoCancel = (type == "yesnocancel");
            bool isYesNo = (type == "yesno");
            bool isOkCancel = (type == "okcancel");
            bool isRetryCancel = (type == "retrycancel");

            GtkButtonsType buttons = GTK_BUTTONS_OK;
            if (isOkCancel) {
                buttons = GTK_BUTTONS_OK_CANCEL;
            } else if (isYesNo) {
                buttons = GTK_BUTTONS_YES_NO;
            } else if (isYesNoCancel || isRetryCancel) {
                buttons = GTK_BUTTONS_NONE;
            }

            GtkWidget *dialog = gtk_message_dialog_new(
                nullptr,
                GTK_DIALOG_MODAL,
                MapIconType(icon),
                buttons,
                "%s",
                StringOrEmpty(message));

            gtk_window_set_title(GTK_WINDOW(dialog), StringOrEmpty(title));

            if (isYesNoCancel) {
                gtk_dialog_add_button(GTK_DIALOG(dialog), "_Yes", GTK_RESPONSE_YES);
                gtk_dialog_add_button(GTK_DIALOG(dialog), "_No", GTK_RESPONSE_NO);
                gtk_dialog_add_button(GTK_DIALOG(dialog), "_Cancel", GTK_RESPONSE_CANCEL);
            } else if (isRetryCancel) {
                gtk_dialog_add_button(GTK_DIALOG(dialog), "_Retry", GTK_RESPONSE_RETRY);
                gtk_dialog_add_button(GTK_DIALOG(dialog), "_Cancel", GTK_RESPONSE_CANCEL);
            }

            int def = defaultButton;
            if (def < 0 || def > 2) {
                def = 1;
            }

            if (isYesNoCancel) {
                if (def == 0) {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_CANCEL);
                } else if (def == 2) {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_NO);
                } else {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_YES);
                }
            } else if (isYesNo) {
                if (def == 0) {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_NO);
                } else {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_YES);
                }
            } else if (isOkCancel) {
                if (def == 0) {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_CANCEL);
                } else {
                    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
                }
            } else {
                gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
            }

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            gtk_widget_destroy(dialog);
            FlushGtkEvents();

            if (response == GTK_RESPONSE_OK || response == GTK_RESPONSE_YES || response == GTK_RESPONSE_RETRY) {
                return 1;
            }
            if (response == GTK_RESPONSE_NO) {
                return isYesNoCancel ? 2 : 0;
            }
            return 0;
#elif defined(_WIN32)
            std::string icon = ToLower(iconType);
            UINT uType = 0;
            if (icon == "warning")
                uType = MB_ICONWARNING;
            else if (icon == "error")
                uType = MB_ICONERROR;
            else if (icon == "question")
                uType = MB_ICONQUESTION;
            else
                uType = MB_ICONINFORMATION;

            std::string type = ToLower(dialogType);
            if (type == "okcancel")
                uType |= MB_OKCANCEL;
            else if (type == "yesno")
                uType |= MB_YESNO;
            else if (type == "yesnocancel")
                uType |= MB_YESNOCANCEL;
            else if (type == "retrycancel")
                uType |= MB_RETRYCANCEL;
            else
                uType |= MB_OK;

            int def = defaultButton;
            if (def < 0 || def > 2) def = 1;
            if (def == 0)
                uType |= MB_DEFBUTTON2;
            else if (def == 2)
                uType |= MB_DEFBUTTON3;

            int ret = ::MessageBoxA(nullptr, StringOrEmpty(message), StringOrEmpty(title), uType);
            if (ret == IDOK || ret == IDYES || ret == IDRETRY) return 1;
            if (ret == IDNO) return 0;
            return 0;
#else
            (void)title;
            (void)message;
            (void)dialogType;
            (void)iconType;
            (void)defaultButton;
            return 0;
#endif
        }

        DString InputBox(const DString &title, const DString &message, const DString &defaultInput, bool hasDefaultInput) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return DString();
            }

            GtkWidget *dialog = gtk_dialog_new_with_buttons(
                StringOrEmpty(title),
                nullptr,
                GTK_DIALOG_MODAL,
                "_Cancel",
                GTK_RESPONSE_CANCEL,
                "_OK",
                GTK_RESPONSE_OK,
                nullptr);

            GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
            GtkWidget *label = gtk_label_new(StringOrEmpty(message));
            gtk_container_add(GTK_CONTAINER(content), label);
            GtkWidget *entry = gtk_entry_new();
            if (hasDefaultInput) {
                gtk_entry_set_text(GTK_ENTRY(entry), StringOrEmpty(defaultInput));
            }
            gtk_container_add(GTK_CONTAINER(content), entry);
            gtk_widget_show_all(dialog);
            gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            DString result;
            if (response == GTK_RESPONSE_OK) {
                const char *text = gtk_entry_get_text(GTK_ENTRY(entry));
                result = DString(text ? text : "");
            }

            gtk_widget_destroy(dialog);
            FlushGtkEvents();
            return result;
#elif defined(_WIN32)
            HINSTANCE hInst = GetModuleHandleA(nullptr);
            WNDCLASSEXA wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = InputBoxWndProc;
            wc.hInstance = hInst;
            wc.lpszClassName = "QbxInputBox";
            wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
            ATOM atom = RegisterClassExA(&wc);
            if (atom == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
                return DString();
            }

            InputBoxState state;
            state.title = StringOrEmpty(title);
            state.message = StringOrEmpty(message);
            state.defaultText = (hasDefaultInput ? StringOrEmpty(defaultInput) : "");

            HWND hDlg = CreateWindowExA(
                WS_EX_DLGMODALFRAME,
                "QbxInputBox",
                state.title,
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                CW_USEDEFAULT, CW_USEDEFAULT, 320, 180,
                nullptr, nullptr, hInst, &state);

            if (!hDlg) {
                UnregisterClassA("QbxInputBox", hInst);
                return DString();
            }

            MSG msg;
            while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }

            UnregisterClassA("QbxInputBox", hInst);
            return DString(state.result);
#else
            (void)title;
            (void)message;
            (void)defaultInput;
            (void)hasDefaultInput;
            return DString();
#endif
        }

        DString SelectFolderDialog(const DString &title, const DString &defaultPath) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return DString();
            }

            GtkWidget *dialog = gtk_file_chooser_dialog_new(
                StringOrEmpty(title),
                nullptr,
                GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                "_Cancel",
                GTK_RESPONSE_CANCEL,
                "_Select",
                GTK_RESPONSE_ACCEPT,
                nullptr);

            if (defaultPath.Length() > 0) {
                GFile *file = g_file_new_for_path(StringOrEmpty(defaultPath));
                if (file) {
                    gtk_file_chooser_set_current_folder_file(GTK_FILE_CHOOSER(dialog), file, nullptr);
                    g_object_unref(file);
                }
            }

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            DString result;
            if (response == GTK_RESPONSE_ACCEPT) {
                char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
                if (filename) {
                    result = DString(filename);
                    g_free(filename);
                }
            }

            gtk_widget_destroy(dialog);
            FlushGtkEvents();
            return result;
#elif defined(_WIN32)
            BROWSEINFOA bi{};
            char displayName[MAX_PATH] = {};
            bi.hwndOwner = nullptr;
            bi.pszDisplayName = displayName;
            bi.lpszTitle = StringOrEmpty(title);
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

            LPITEMIDLIST pidlRoot = nullptr;
            if (defaultPath.Length() > 0) {
                std::wstring widePath = Utf8ToWide(StringOrEmpty(defaultPath));
                if (SUCCEEDED(SHParseDisplayName(widePath.c_str(), nullptr, &pidlRoot, 0, nullptr))) {
                    bi.pidlRoot = pidlRoot;
                }
            }

            LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
            DString result;
            if (pidl) {
                char path[MAX_PATH];
                if (SHGetPathFromIDListA(pidl, path)) {
                    result = DString(path);
                }
                CoTaskMemFree(pidl);
            }
            if (pidlRoot) {
                CoTaskMemFree(pidlRoot);
            }
            return result;
#else
            (void)title;
            (void)defaultPath;
            return DString();
#endif
        }

        uint32_t ColorChooserDialog(const DString &title, uint32_t defaultRGB) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return 0;
            }

            GtkWidget *dialog = gtk_color_chooser_dialog_new(StringOrEmpty(title), nullptr);

            GdkRGBA rgba;
            rgba.red = ((defaultRGB >> 16) & 0xFF) / 255.0;
            rgba.green = ((defaultRGB >> 8) & 0xFF) / 255.0;
            rgba.blue = (defaultRGB & 0xFF) / 255.0;
            rgba.alpha = 1.0;
            gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(dialog), &rgba);

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            uint32_t result = 0;
            if (response == GTK_RESPONSE_OK) {
                gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(dialog), &rgba);
                uint8_t r = static_cast<uint8_t>(rgba.red * 255.0 + 0.5);
                uint8_t g = static_cast<uint8_t>(rgba.green * 255.0 + 0.5);
                uint8_t b = static_cast<uint8_t>(rgba.blue * 255.0 + 0.5);
                result = (0xFFu << 24) |
                         (static_cast<uint32_t>(r) << 16) |
                         (static_cast<uint32_t>(g) << 8) |
                         static_cast<uint32_t>(b);
            }

            gtk_widget_destroy(dialog);
            FlushGtkEvents();
            return result;
#elif defined(_WIN32)
            static COLORREF customColors[16] = {};
            CHOOSECOLORA cc{};
            cc.lStructSize = sizeof(cc);
            cc.hwndOwner = nullptr;
            cc.lpCustColors = customColors;
            cc.rgbResult = RGB(static_cast<uint8_t>((defaultRGB >> 16) & 0xFF),
                               static_cast<uint8_t>((defaultRGB >> 8) & 0xFF),
                               static_cast<uint8_t>(defaultRGB & 0xFF));
            cc.Flags = CC_RGBINIT | CC_FULLOPEN;
            if (ChooseColorA(&cc)) {
                uint8_t r = GetRValue(cc.rgbResult);
                uint8_t g = GetGValue(cc.rgbResult);
                uint8_t b = GetBValue(cc.rgbResult);
                return (0xFFu << 24) |
                       (static_cast<uint32_t>(r) << 16) |
                       (static_cast<uint32_t>(g) << 8) |
                       static_cast<uint32_t>(b);
            }
            (void)title;
            return 0;
#else
            (void)title;
            (void)defaultRGB;
            return 0;
#endif
        }

        DString OpenFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription,
                               bool allowMultipleSelects) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return DString();
            }

            GtkWidget *dialog = gtk_file_chooser_dialog_new(
                StringOrEmpty(title),
                nullptr,
                GTK_FILE_CHOOSER_ACTION_OPEN,
                "_Cancel",
                GTK_RESPONSE_CANCEL,
                "_Open",
                GTK_RESPONSE_ACCEPT,
                nullptr);

            gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(dialog), allowMultipleSelects ? TRUE : FALSE);

            std::string_view pathSv = defaultPathAndFile;
            if (!pathSv.empty()) {
                std::filesystem::path p(pathSv);
                std::string folder = p.parent_path().string();
                std::string name = p.filename().string();
                if (!folder.empty()) {
                    GFile *file = g_file_new_for_path(folder.c_str());
                    if (file) {
                        gtk_file_chooser_set_current_folder_file(GTK_FILE_CHOOSER(dialog), file, nullptr);
                        g_object_unref(file);
                    }
                }
                if (!name.empty()) {
                    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), name.c_str());
                }
            }

            auto patterns = SplitPatterns(filterPatterns);
            if (!patterns.empty()) {
                GtkFileFilter *filter = gtk_file_filter_new();
                for (const std::string &pat : patterns) {
                    if (!pat.empty()) {
                        gtk_file_filter_add_pattern(filter, pat.c_str());
                    }
                }
                if (singleFilterDescription.Length() > 0) {
                    gtk_file_filter_set_name(filter, StringOrEmpty(singleFilterDescription));
                }
                gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
            }

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            DString result;
            if (response == GTK_RESPONSE_ACCEPT) {
                if (allowMultipleSelects) {
                    GSList *files = gtk_file_chooser_get_filenames(GTK_FILE_CHOOSER(dialog));
                    std::string joined;
                    for (GSList *iter = files; iter; iter = iter->next) {
                        if (iter->data) {
                            if (!joined.empty()) {
                                joined.push_back('|');
                            }
                            joined += static_cast<char *>(iter->data);
                        }
                    }
                    g_slist_free_full(files, g_free);
                    result = DString(joined);
                } else {
                    char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
                    if (filename) {
                        result = DString(filename);
                        g_free(filename);
                    }
                }
            }

            gtk_widget_destroy(dialog);
            FlushGtkEvents();
            return result;
#elif defined(_WIN32)
            char buffer[4096] = {};
            OPENFILENAMEA ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = nullptr;
            ofn.lpstrFile = buffer;
            ofn.nMaxFile = static_cast<DWORD>(sizeof(buffer));
            ofn.lpstrTitle = StringOrEmpty(title);
            ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            if (allowMultipleSelects) {
                ofn.Flags |= OFN_ALLOWMULTISELECT;
            }

            std::string initialDir;
            std::string initialFile;
            std::string_view pathSv = defaultPathAndFile;
            if (!pathSv.empty()) {
                std::filesystem::path p(pathSv);
                if (p.has_parent_path()) {
                    initialDir = p.parent_path().string();
                    ofn.lpstrInitialDir = initialDir.c_str();
                }
                initialFile = p.filename().string();
                if (initialFile.size() < sizeof(buffer)) {
                    std::memcpy(buffer, initialFile.c_str(), initialFile.size());
                }
            }

            std::string filter;
            auto patterns = SplitPatterns(filterPatterns);
            if (!patterns.empty()) {
                std::string desc = (singleFilterDescription.Length() > 0 ? singleFilterDescription.Data() : "Files");
                filter.append(desc);
                filter.push_back('\0');
                for (std::size_t i = 0; i < patterns.size(); ++i) {
                    if (i > 0) {
                        filter.append(";");
                    }
                    filter.append(patterns[i]);
                }
                filter.push_back('\0');
                filter.push_back('\0');
                ofn.lpstrFilter = filter.c_str();
            }

            if (!GetOpenFileNameA(&ofn)) {
                return DString();
            }

            if (!allowMultipleSelects) {
                return DString(buffer);
            }

            // Multi-select: first string is the directory, followed by filenames.
            std::string directory = buffer;
            std::string joined;
            char *ptr = buffer + directory.size() + 1;
            if (ptr[0] == '\0') {
                // Only one file was selected; buffer contains the full path.
                return DString(directory);
            }

            while (ptr[0] != '\0') {
                if (!joined.empty()) {
                    joined.push_back('|');
                }
                joined += directory;
                if (!directory.empty() && directory.back() != '\\' && directory.back() != '/') {
                    joined.push_back('\\');
                }
                joined += ptr;
                ptr += std::strlen(ptr) + 1;
            }
            return DString(joined);
#else
            (void)title;
            (void)defaultPathAndFile;
            (void)filterPatterns;
            (void)singleFilterDescription;
            (void)allowMultipleSelects;
            return DString();
#endif
        }

        DString SaveFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription) {
#if defined(QBX_GUI_GTK3)
            if (!EnsureGtk()) {
                return DString();
            }

            GtkWidget *dialog = gtk_file_chooser_dialog_new(
                StringOrEmpty(title),
                nullptr,
                GTK_FILE_CHOOSER_ACTION_SAVE,
                "_Cancel",
                GTK_RESPONSE_CANCEL,
                "_Save",
                GTK_RESPONSE_ACCEPT,
                nullptr);

            gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);

            std::string_view pathSv = defaultPathAndFile;
            if (!pathSv.empty()) {
                std::filesystem::path p(pathSv);
                std::string folder = p.parent_path().string();
                std::string name = p.filename().string();
                if (!folder.empty()) {
                    GFile *file = g_file_new_for_path(folder.c_str());
                    if (file) {
                        gtk_file_chooser_set_current_folder_file(GTK_FILE_CHOOSER(dialog), file, nullptr);
                        g_object_unref(file);
                    }
                }
                if (!name.empty()) {
                    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), name.c_str());
                }
            }

            auto patterns = SplitPatterns(filterPatterns);
            if (!patterns.empty()) {
                GtkFileFilter *filter = gtk_file_filter_new();
                for (const std::string &pat : patterns) {
                    if (!pat.empty()) {
                        gtk_file_filter_add_pattern(filter, pat.c_str());
                    }
                }
                if (singleFilterDescription.Length() > 0) {
                    gtk_file_filter_set_name(filter, StringOrEmpty(singleFilterDescription));
                }
                gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
            }

            gint response = gtk_dialog_run(GTK_DIALOG(dialog));
            DString result;
            if (response == GTK_RESPONSE_ACCEPT) {
                char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
                if (filename) {
                    result = DString(filename);
                    g_free(filename);
                }
            }

            gtk_widget_destroy(dialog);
            FlushGtkEvents();
            return result;
#elif defined(_WIN32)
            char buffer[MAX_PATH] = {};
            OPENFILENAMEA ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = nullptr;
            ofn.lpstrFile = buffer;
            ofn.nMaxFile = static_cast<DWORD>(sizeof(buffer));
            ofn.lpstrTitle = StringOrEmpty(title);
            ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;

            std::string initialDir;
            std::string_view pathSv = defaultPathAndFile;
            if (!pathSv.empty()) {
                std::filesystem::path p(pathSv);
                if (p.has_parent_path()) {
                    initialDir = p.parent_path().string();
                    ofn.lpstrInitialDir = initialDir.c_str();
                }
                std::string initialFile = p.filename().string();
                if (initialFile.size() < sizeof(buffer)) {
                    std::memcpy(buffer, initialFile.c_str(), initialFile.size());
                }
            }

            std::string filter;
            auto patterns = SplitPatterns(filterPatterns);
            if (!patterns.empty()) {
                std::string desc = (singleFilterDescription.Length() > 0 ? singleFilterDescription.Data() : "Files");
                filter.append(desc);
                filter.push_back('\0');
                for (std::size_t i = 0; i < patterns.size(); ++i) {
                    if (i > 0) {
                        filter.append(";");
                    }
                    filter.append(patterns[i]);
                }
                filter.push_back('\0');
                filter.push_back('\0');
                ofn.lpstrFilter = filter.c_str();
            }

            if (!GetSaveFileNameA(&ofn)) {
                return DString();
            }
            return DString(buffer);
#else
            (void)title;
            (void)defaultPathAndFile;
            (void)filterPatterns;
            (void)singleFilterDescription;
            return DString();
#endif
        }

    } // namespace Gui

} // namespace QBX

#endif // !defined(__APPLE__)

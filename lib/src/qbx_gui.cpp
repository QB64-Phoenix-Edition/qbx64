#include "qbx_gui.hpp"

#include "../external/tinyfiledialogs/tinyfiledialogs.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace QBX {

    namespace {

        std::string ToLower(std::string_view s) {
            std::string out(s);
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        const char *NullIfEmpty(const DString &s) {
            return s.Length() > 0 ? s.Data() : nullptr;
        }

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

    } // namespace

    namespace Gui {

        void Beep() {
            tinyfd_beep();
        }

        void NotifyPopup(const DString &title, const DString &message, const DString &iconType) {
            std::string icon = ToLower(iconType);
            if (icon.empty()) {
                icon = "info";
            }
            tinyfd_notifyPopup(NullIfEmpty(title), NullIfEmpty(message), icon.c_str());
        }

        int32_t MessageBox(const DString &title, const DString &message, const DString &dialogType, const DString &iconType, int32_t defaultButton) {
            std::string type = ToLower(dialogType);
            if (type.empty()) {
                type = "ok";
            }
            std::string icon = ToLower(iconType);
            if (icon.empty()) {
                icon = "info";
            }
            if (defaultButton < 0 || defaultButton > 2) {
                defaultButton = 1;
            }
            return static_cast<int32_t>(tinyfd_messageBox(NullIfEmpty(title), NullIfEmpty(message), type.c_str(), icon.c_str(), defaultButton));
        }

        DString InputBox(const DString &title, const DString &message, const DString &defaultInput, bool hasDefaultInput) {
            const char *defaultText = "";
            if (hasDefaultInput) {
                defaultText = defaultInput.Length() > 0 ? defaultInput.Data() : nullptr;
            }
            const char *result = tinyfd_inputBox(NullIfEmpty(title), NullIfEmpty(message), defaultText);
            return DString(result ? result : "");
        }

        DString SelectFolderDialog(const DString &title, const DString &defaultPath) {
            const char *result = tinyfd_selectFolderDialog(NullIfEmpty(title), NullIfEmpty(defaultPath));
            return DString(result ? result : "");
        }

        uint32_t ColorChooserDialog(const DString &title, uint32_t defaultRGB) {
            uint8_t rgb[3] = {
                static_cast<uint8_t>((defaultRGB >> 16) & 0xFF),
                static_cast<uint8_t>((defaultRGB >> 8) & 0xFF),
                static_cast<uint8_t>(defaultRGB & 0xFF),
            };
            const char *result = tinyfd_colorChooser(NullIfEmpty(title), nullptr, rgb, rgb);
            if (!result) {
                return 0;
            }
            return (static_cast<uint32_t>(0xFF) << 24) | (static_cast<uint32_t>(rgb[0]) << 16) | (static_cast<uint32_t>(rgb[1]) << 8) |
                   static_cast<uint32_t>(rgb[2]);
        }

        DString OpenFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription,
                               bool allowMultipleSelects) {
            std::vector<std::string> patterns = SplitPatterns(filterPatterns);
            std::vector<const char *> patternPtrs;
            for (std::string &p : patterns) {
                if (!p.empty()) {
                    patternPtrs.push_back(p.c_str());
                }
            }
            const char *filterDesc = NullIfEmpty(singleFilterDescription);
            const char *result = tinyfd_openFileDialog(NullIfEmpty(title), NullIfEmpty(defaultPathAndFile), static_cast<int>(patternPtrs.size()),
                                                       patternPtrs.empty() ? nullptr : patternPtrs.data(), filterDesc, allowMultipleSelects ? 1 : 0);
            return DString(result ? result : "");
        }

        DString SaveFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription) {
            std::vector<std::string> patterns = SplitPatterns(filterPatterns);
            std::vector<const char *> patternPtrs;
            for (std::string &p : patterns) {
                if (!p.empty()) {
                    patternPtrs.push_back(p.c_str());
                }
            }
            const char *filterDesc = NullIfEmpty(singleFilterDescription);
            const char *result = tinyfd_saveFileDialog(NullIfEmpty(title), NullIfEmpty(defaultPathAndFile), static_cast<int>(patternPtrs.size()),
                                                       patternPtrs.empty() ? nullptr : patternPtrs.data(), filterDesc);
            return DString(result ? result : "");
        }

    } // namespace Gui

} // namespace QBX

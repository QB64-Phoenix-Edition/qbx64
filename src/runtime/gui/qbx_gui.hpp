#pragma once

#include "string/qbx_string.hpp"

#include <cstdint>

namespace QBX {

    namespace Gui {

        void Beep();
        void NotifyPopup(const DString &title, const DString &message, const DString &iconType);
        int32_t MessageBox(const DString &title, const DString &message, const DString &dialogType, const DString &iconType, int32_t defaultButton);
        DString InputBox(const DString &title, const DString &message, const DString &defaultInput, bool hasDefaultInput);
        DString SelectFolderDialog(const DString &title, const DString &defaultPath);
        uint32_t ColorChooserDialog(const DString &title, uint32_t defaultRGB);
        DString OpenFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription,
                               bool allowMultipleSelects);
        DString SaveFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription);

    } // namespace Gui

} // namespace QBX

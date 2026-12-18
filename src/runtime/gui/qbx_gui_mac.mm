#include "qbx_gui.hpp"
#include "system/qbx_process.hpp"

#if defined(__APPLE__)

#include <Cocoa/Cocoa.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace QBX {

    namespace {

        const char *StringOrEmpty(const DString &s) {
            return s.Length() > 0 ? s.Data() : "";
        }

        std::string ToLower(std::string_view s) {
            std::string out(s);
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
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

        std::vector<std::string> StripWildcards(const std::vector<std::string> &patterns) {
            std::vector<std::string> result;
            for (const std::string &pat : patterns) {
                if (pat.empty()) {
                    continue;
                }
                std::string ext = pat;
                while (!ext.empty() && (ext.front() == '*' || ext.front() == '.')) {
                    ext.erase(ext.begin());
                }
                if (!ext.empty()) {
                    result.push_back(ext);
                }
            }
            return result;
        }

        NSString *StringToNSString(const char *s) {
            return s && s[0] ? [NSString stringWithUTF8String:s] : @"";
        }

        void EnsureAppKit() {
            static bool loaded = false;
            if (!loaded) {
                NSApplicationLoad();
                loaded = true;
            }
        }

        NSAlertStyle MapIconType(const std::string &icon) {
            if (icon == "warning") return NSWarningAlertStyle;
            if (icon == "error") return NSCriticalAlertStyle;
            return NSInformationalAlertStyle;
        }

        std::string EscapeAppleScriptString(std::string_view text) {
            std::string escaped;
            escaped.reserve(text.size());
            for (char ch : text) {
                if (ch == '\\') {
                    escaped += "\\\\";
                } else if (ch == '"') {
                    escaped += "\\\"";
                } else if (ch == '\n') {
                    escaped += "\\n";
                } else if (ch == '\r') {
                    escaped += "\\r";
                } else if (ch == '\t') {
                    escaped += "\\t";
                } else {
                    escaped.push_back(ch);
                }
            }
            return escaped;
        }

    } // namespace

    namespace Gui {

        void Beep() {
            NSBeep();
        }

        void NotifyPopup(const DString &title, const DString &message, const DString &iconType) {
            const std::string lowerIcon = ToLower(StringOrEmpty(iconType));
            (void)lowerIcon; // AppleScript display notification uses the app icon uniformly.
            const std::string titleStr = (title.Length() > 0 && title.Data()) ? std::string(title.Data(), static_cast<std::size_t>(title.Length())) : "";
            const std::string msgStr = (message.Length() > 0 && message.Data()) ? std::string(message.Data(), static_cast<std::size_t>(message.Length())) : "";

            std::string script = "try\n  display notification \"" + EscapeAppleScriptString(msgStr) + "\"";
            if (!titleStr.empty()) {
                script += " with title \"" + EscapeAppleScriptString(titleStr) + "\"";
            }
            script += "\nend try";
            QBX::Process::Run({"/usr/bin/osascript", "-e", script}, nullptr, true, false);
        }

        int32_t MessageBox(const DString &title, const DString &message, const DString &dialogType, const DString &iconType, int32_t defaultButton) {
            EnsureAppKit();

            std::string type = ToLower(dialogType);
            std::string icon = ToLower(iconType);
            if (type.empty()) {
                type = "ok";
            }
            if (icon.empty()) {
                icon = "info";
            }

            int def = defaultButton;
            if (def < 0 || def > 2) {
                def = 1;
            }

            @autoreleasepool {
                NSAlert *alert = [[[NSAlert alloc] init] autorelease];
                [alert setMessageText:StringToNSString(StringOrEmpty(title))];
                [alert setInformativeText:StringToNSString(StringOrEmpty(message))];
                [alert setAlertStyle:MapIconType(icon)];

                NSButton *btnDefault = nil;
                NSButton *first = nil;
                NSButton *second = nil;
                NSButton *third = nil;

                if (type == "okcancel") {
                    first = [alert addButtonWithTitle:@"OK"];
                    second = [alert addButtonWithTitle:@"Cancel"];
                    btnDefault = (def == 0) ? second : first;
                } else if (type == "yesno") {
                    first = [alert addButtonWithTitle:@"Yes"];
                    second = [alert addButtonWithTitle:@"No"];
                    btnDefault = (def == 0) ? second : first;
                } else if (type == "yesnocancel") {
                    first = [alert addButtonWithTitle:@"Yes"];
                    second = [alert addButtonWithTitle:@"No"];
                    third = [alert addButtonWithTitle:@"Cancel"];
                    if (def == 0) {
                        btnDefault = third;
                    } else if (def == 2) {
                        btnDefault = second;
                    } else {
                        btnDefault = first;
                    }
                } else if (type == "retrycancel") {
                    first = [alert addButtonWithTitle:@"Retry"];
                    second = [alert addButtonWithTitle:@"Cancel"];
                    btnDefault = (def == 0) ? second : first;
                } else {
                    first = [alert addButtonWithTitle:@"OK"];
                    btnDefault = first;
                }

                if (btnDefault) {
                    [btnDefault setKeyEquivalent:@"\r"];
                }

                NSInteger response = [alert runModal];

                if (type == "yesnocancel") {
                    if (response == NSAlertThirdButtonReturn) {
                        return 0; // Cancel
                    }
                    if (response == NSAlertSecondButtonReturn) {
                        return 2; // No
                    }
                    return 1; // Yes
                }

                if (type == "okcancel" || type == "yesno" || type == "retrycancel") {
                    return (response == NSAlertFirstButtonReturn) ? 1 : 0;
                }

                return (response == NSAlertFirstButtonReturn) ? 1 : 0;
            }
        }

        DString InputBox(const DString &title, const DString &message, const DString &defaultInput, bool hasDefaultInput) {
            EnsureAppKit();

            @autoreleasepool {
                NSAlert *alert = [[[NSAlert alloc] init] autorelease];
                [alert setMessageText:StringToNSString(StringOrEmpty(title))];
                [alert setInformativeText:StringToNSString(StringOrEmpty(message))];

                NSButton *okButton = [alert addButtonWithTitle:@"OK"];
                [alert addButtonWithTitle:@"Cancel"];
                [okButton setKeyEquivalent:@"\r"];

                NSTextField *textField = [[[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 300, 22)] autorelease];
                if (hasDefaultInput) {
                    [textField setStringValue:StringToNSString(StringOrEmpty(defaultInput))];
                }
                [alert setAccessoryView:textField];

                NSInteger response = [alert runModal];
                if (response == NSAlertFirstButtonReturn) {
                    return DString([[textField stringValue] UTF8String]);
                }
                return DString();
            }
        }

        DString SelectFolderDialog(const DString &title, const DString &defaultPath) {
            EnsureAppKit();

            @autoreleasepool {
                NSOpenPanel *panel = [NSOpenPanel openPanel];
                [panel setCanChooseFiles:NO];
                [panel setCanChooseDirectories:YES];
                [panel setAllowsMultipleSelection:NO];
                [panel setTitle:StringToNSString(StringOrEmpty(title))];

                if (defaultPath.Length() > 0) {
                    [panel setDirectoryURL:[NSURL fileURLWithPath:StringToNSString(StringOrEmpty(defaultPath))]];
                }

                NSInteger response = [panel runModal];
                if (response == NSModalResponseOK) {
                    NSURL *url = [[panel URLs] firstObject];
                    if (url) {
                        return DString([[url path] UTF8String]);
                    }
                }
                return DString();
            }
        }

        uint32_t ColorChooserDialog(const DString &title, uint32_t defaultRGB) {
            EnsureAppKit();

            @autoreleasepool {
                NSAlert *alert = [[[NSAlert alloc] init] autorelease];
                [alert setMessageText:StringToNSString(StringOrEmpty(title))];

                NSButton *okButton = [alert addButtonWithTitle:@"OK"];
                [alert addButtonWithTitle:@"Cancel"];
                [okButton setKeyEquivalent:@"\r"];

                NSColor *color = [NSColor colorWithCalibratedRed:((defaultRGB >> 16) & 0xFF) / 255.0
                                                             green:((defaultRGB >> 8) & 0xFF) / 255.0
                                                              blue:(defaultRGB & 0xFF) / 255.0
                                                             alpha:1.0];

                NSColorWell *colorWell = [[[NSColorWell alloc] initWithFrame:NSMakeRect(0, 0, 100, 44)] autorelease];
                [colorWell setColor:color];
                [alert setAccessoryView:colorWell];

                NSInteger response = [alert runModal];
                if (response != NSAlertFirstButtonReturn) {
                    return 0;
                }

                NSColor *rgb = [[colorWell color] colorUsingColorSpace:[NSColorSpace genericRGBColorSpace]];
                if (!rgb) {
                    return 0;
                }

                CGFloat rValue = 0, gValue = 0, bValue = 0, aValue = 0;
                [rgb getRed:&rValue green:&gValue blue:&bValue alpha:&aValue];
                uint8_t r = static_cast<uint8_t>(rValue * 255.0 + 0.5);
                uint8_t g = static_cast<uint8_t>(gValue * 255.0 + 0.5);
                uint8_t b = static_cast<uint8_t>(bValue * 255.0 + 0.5);
                return (0xFFu << 24) |
                       (static_cast<uint32_t>(r) << 16) |
                       (static_cast<uint32_t>(g) << 8) |
                       static_cast<uint32_t>(b);
            }
        }

        DString OpenFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription,
                               bool allowMultipleSelects) {
            EnsureAppKit();

            @autoreleasepool {
                NSOpenPanel *panel = [NSOpenPanel openPanel];
                [panel setCanChooseFiles:YES];
                [panel setCanChooseDirectories:NO];
                [panel setAllowsMultipleSelection:allowMultipleSelects ? YES : NO];
                [panel setTitle:StringToNSString(StringOrEmpty(title))];
                (void)singleFilterDescription;

                std::string_view pathSv = defaultPathAndFile;
                if (!pathSv.empty()) {
                    std::string pathStr(pathSv);
                    std::size_t slash = pathStr.find_last_of("/\\");
                    if (slash != std::string::npos) {
                        NSString *dir = [NSString stringWithUTF8String:pathStr.substr(0, slash).c_str()];
                        NSString *name = [NSString stringWithUTF8String:pathStr.substr(slash + 1).c_str()];
                        [panel setDirectoryURL:[NSURL fileURLWithPath:dir]];
                        [panel setNameFieldStringValue:name];
                    } else {
                        [panel setNameFieldStringValue:[NSString stringWithUTF8String:pathStr.c_str()]];
                    }
                }

                auto patterns = StripWildcards(SplitPatterns(filterPatterns));
                if (!patterns.empty()) {
                    NSMutableArray *types = [NSMutableArray arrayWithCapacity:static_cast<NSUInteger>(patterns.size())];
                    for (const std::string &ext : patterns) {
                        [types addObject:[NSString stringWithUTF8String:ext.c_str()]];
                    }
                    [panel setAllowedFileTypes:types];
                }

                NSInteger response = [panel runModal];
                if (response != NSModalResponseOK) {
                    return DString();
                }

                if (allowMultipleSelects) {
                    std::string joined;
                    for (NSURL *url in [panel URLs]) {
                        if (!joined.empty()) {
                            joined.push_back('|');
                        }
                        joined += [[url path] UTF8String];
                    }
                    return DString(joined);
                } else {
                    NSURL *url = [panel URL];
                    if (url) {
                        return DString([[url path] UTF8String]);
                    }
                }
                return DString();
            }
        }

        DString SaveFileDialog(const DString &title, const DString &defaultPathAndFile, const DString &filterPatterns, const DString &singleFilterDescription) {
            EnsureAppKit();

            @autoreleasepool {
                NSSavePanel *panel = [NSSavePanel savePanel];
                [panel setTitle:StringToNSString(StringOrEmpty(title))];
                (void)singleFilterDescription;

                std::string_view pathSv = defaultPathAndFile;
                if (!pathSv.empty()) {
                    std::string pathStr(pathSv);
                    std::size_t slash = pathStr.find_last_of("/\\");
                    if (slash != std::string::npos) {
                        NSString *dir = [NSString stringWithUTF8String:pathStr.substr(0, slash).c_str()];
                        NSString *name = [NSString stringWithUTF8String:pathStr.substr(slash + 1).c_str()];
                        [panel setDirectoryURL:[NSURL fileURLWithPath:dir]];
                        [panel setNameFieldStringValue:name];
                    } else {
                        [panel setNameFieldStringValue:[NSString stringWithUTF8String:pathStr.c_str()]];
                    }
                }

                auto patterns = StripWildcards(SplitPatterns(filterPatterns));
                if (!patterns.empty()) {
                    NSMutableArray *types = [NSMutableArray arrayWithCapacity:static_cast<NSUInteger>(patterns.size())];
                    for (const std::string &ext : patterns) {
                        [types addObject:[NSString stringWithUTF8String:ext.c_str()]];
                    }
                    [panel setAllowedFileTypes:types];
                }

                NSInteger response = [panel runModal];
                if (response == NSModalResponseOK) {
                    NSURL *url = [panel URL];
                    if (url) {
                        return DString([[url path] UTF8String]);
                    }
                }
                return DString();
            }
        }

    } // namespace Gui

} // namespace QBX

#endif // defined(__APPLE__)

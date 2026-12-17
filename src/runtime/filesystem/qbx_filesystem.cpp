// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_filesystem.hpp"
#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"

#include "math/qbx_boolean.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <initguid.h>
#    include <knownfolders.h>
#    include <shlobj.h>
#    include <windows.h>
#    undef CreateDirectory
#    undef RemoveDirectory
#endif

namespace QBX {

    namespace FileSystem {

        void ChangeDirectory(std::string_view path) {
            std::error_code ec;
            std::filesystem::current_path(std::filesystem::path(path), ec);
        }

        void CreateDirectory(std::string_view path) {
            std::error_code ec;
            std::filesystem::create_directory(std::filesystem::path(path), ec);
        }

        void RemoveDirectory(std::string_view path) {
            std::error_code ec;
            std::filesystem::remove(std::filesystem::path(path), ec);
        }

        void Rename(std::string_view oldPath, std::string_view newPath) {
            std::error_code ec;
            std::filesystem::rename(std::filesystem::path(oldPath), std::filesystem::path(newPath), ec);
        }

        void Bload(const char *filename, void *dst, int64_t size) {
            if (!filename || Error::IsPending())
                return;
            // A BSAVE file starts with:
            // 1 byte: 0xFD
            // 2 bytes: segment
            // 2 bytes: offset
            // 2 bytes: size
            std::FILE *f = std::fopen(filename, "rb");
            if (!f) {
                Error::Raise(Error::Code::FileNotFound);
                return;
            }
            uint8_t header[7];
            if (std::fread(header, 1, 7, f) != 7) {
                std::fclose(f);
                Error::Raise(Error::Code::BadFileName);
                return;
            }
            if (header[0] != 0xFD) {
                std::fclose(f);
                Error::Raise(Error::Code::BadFileName); // Or InvalidFormat?
                return;
            }
            int32_t bsaveSize = header[5] | (header[6] << 8);
            if (bsaveSize == 0) {
                // If 0, it means it's larger than 65535, maybe we read until EOF
                // Wait, QB64 says if size > 65535, header stores 0 and you read until EOF
                bsaveSize = -1;
            }

            if (!dst) {
                // For now, BLOAD with offset is not supported without DEF SEG in QBX64.
                // We'd need to write to segment memory.
                std::fclose(f);
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            int64_t readSize = (bsaveSize > 0 && bsaveSize < size) ? bsaveSize : size;
            if (bsaveSize < 0)
                readSize = size;

            std::fread(dst, 1, readSize, f);
            std::fclose(f);
        }

        void Bsave(const char *filename, const void *src, int64_t size) {
            if (!filename || Error::IsPending())
                return;
            if (!src || size < 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
            std::FILE *f = std::fopen(filename, "wb");
            if (!f) {
                Error::Raise(Error::Code::FileNotFound);
                return;
            }
            uint8_t header[7] = {0xFD, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
            int32_t bsaveSize = size > 65535 ? 0 : static_cast<int32_t>(size);
            header[5] = bsaveSize & 0xFF;
            header[6] = (bsaveSize >> 8) & 0xFF;
            std::fwrite(header, 1, 7, f);
            std::fwrite(src, 1, size, f);
            std::fclose(f);
        }

        QBBool FileExists(std::string_view path) {
            std::error_code ec;
            std::filesystem::path p(path);
            return ToQBBool(std::filesystem::exists(p, ec) && std::filesystem::is_regular_file(p, ec));
        }

        QBBool DirExists(std::string_view path) {
            std::error_code ec;
            std::filesystem::path p(path);
            return ToQBBool(std::filesystem::exists(p, ec) && std::filesystem::is_directory(p, ec));
        }

        namespace {

            const char *GetEnv(const char *name) {
                return std::getenv(name);
            }

            std::string EnvOr(const char *name, const std::string &fallback) {
                const char *value = GetEnv(name);
                return value ? value : fallback;
            }

            std::string HomeDir() {
                return EnvOr("HOME", EnvOr("USERPROFILE", ""));
            }

#ifdef _WIN32
            std::string KnownFolderUtf8(REFKNOWNFOLDERID folderId) {
                PWSTR wpath = nullptr;
                if (FAILED(::SHGetKnownFolderPath(folderId, 0, nullptr, &wpath)) || wpath == nullptr) {
                    return "";
                }
                int utf8Len = ::WideCharToMultiByte(CP_UTF8, 0, wpath, -1, nullptr, 0, nullptr, nullptr);
                std::string out;
                if (utf8Len > 1) {
                    out.resize(static_cast<std::size_t>(utf8Len - 1));
                    ::WideCharToMultiByte(CP_UTF8, 0, wpath, -1, out.data(), utf8Len, nullptr, nullptr);
                }
                ::CoTaskMemFree(wpath);
                return out;
            }

            std::string WinTempDir() {
                DWORD len = ::GetTempPathW(0, nullptr);
                if (len == 0) {
                    return EnvOr("TEMP", EnvOr("TMP", ""));
                }
                std::vector<wchar_t> buf(static_cast<std::size_t>(len) + 1, L'\0');
                DWORD written = ::GetTempPathW(static_cast<DWORD>(buf.size()), buf.data());
                if (written == 0 || written >= buf.size()) {
                    return EnvOr("TEMP", EnvOr("TMP", ""));
                }
                int utf8Len = ::WideCharToMultiByte(CP_UTF8, 0, buf.data(), static_cast<int>(written), nullptr, 0, nullptr, nullptr);
                std::string out;
                if (utf8Len > 0) {
                    out.resize(static_cast<std::size_t>(utf8Len));
                    ::WideCharToMultiByte(CP_UTF8, 0, buf.data(), static_cast<int>(written), out.data(), utf8Len, nullptr, nullptr);
                }
                return out;
            }
#endif

            std::string CanonicalSpec(std::string_view spec) {
                std::string result = QBX::String::ToUpper(QBX::String::Trim(spec));
                result.erase(std::remove_if(result.begin(), result.end(), [](char c) { return c == ' ' || c == '(' || c == ')'; }), result.end());
                return result;
            }

            std::string WithSeparator(std::string_view path) {
                if (path.empty()) {
                    return "";
                }
                std::string result(path);
#ifdef _WIN32
                constexpr char sep = '\\';
#else
                constexpr char sep = '/';
#endif
                if (result.back() != sep) {
                    result.push_back(sep);
                }
                return result;
            }

            std::string SubDir(std::string_view base, std::string_view sub) {
                if (base.empty()) {
                    return "";
                }
                std::string result(base);
                if (result.back() != '/' && result.back() != '\\') {
#ifdef _WIN32
                    result.push_back('\\');
#else
                    result.push_back('/');
#endif
                }
                result.append(sub);
                return result;
            }

#if !defined(_WIN32) && !defined(__APPLE__)
            std::string ReadXdgUserDir(const std::string &home, const char *xdgKey, const char *fallbackSub) {
                if (const char *envVal = GetEnv(xdgKey); envVal != nullptr && envVal[0] != '\0') {
                    return envVal;
                }
                std::string configHome = EnvOr("XDG_CONFIG_HOME", SubDir(home, ".config"));
                std::ifstream ifs(SubDir(configHome, "user-dirs.dirs"));
                if (ifs.is_open()) {
                    std::string line;
                    const std::string prefix = std::string(xdgKey) + "=";
                    while (std::getline(ifs, line)) {
                        std::size_t first = line.find_first_not_of(" \t");
                        if (first == std::string::npos || line[first] == '#') {
                            continue;
                        }
                        if (line.compare(first, prefix.size(), prefix) == 0) {
                            std::string val = line.substr(first + prefix.size());
                            if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
                                val = val.substr(1, val.size() - 2);
                            }
                            if (val.rfind("$HOME", 0) == 0) {
                                val = home + val.substr(5);
                            }
                            if (!val.empty()) {
                                return val;
                            }
                        }
                    }
                }
                return SubDir(home, fallbackSub);
            }
#endif

        } // namespace

        DString Dir(std::string_view specification) {
            const std::string spec = CanonicalSpec(specification);
            const std::string home = HomeDir();

            std::string result;

#ifdef _WIN32
            auto pickKnown = [&](REFKNOWNFOLDERID folderId, const char *envFallback, const char *subFallback) {
                std::string p = KnownFolderUtf8(folderId);
                if (p.empty() && envFallback != nullptr) {
                    p = EnvOr(envFallback, "");
                }
                if (p.empty() && subFallback != nullptr) {
                    p = SubDir(home, subFallback);
                }
                return p;
            };

            if (spec == "HOME" || spec == "USER" || spec == "PROFILE" || spec == "USERPROFILE") {
                result = pickKnown(FOLDERID_Profile, "USERPROFILE", "");
                if (result.empty()) {
                    result = home;
                }
            } else if (spec == "DESKTOP" || spec == "MYDESKTOP") {
                result = pickKnown(FOLDERID_Desktop, nullptr, "Desktop");
            } else if (spec == "DOWNLOAD" || spec == "DOWNLOADS" || spec == "MYDOWNLOADS") {
                result = pickKnown(FOLDERID_Downloads, nullptr, "Downloads");
            } else if (spec == "DOCUMENT" || spec == "DOCUMENTS" || spec == "MYDOCUMENTS" || spec == "TEXT" || spec == "MYDOCUMENT") {
                result = pickKnown(FOLDERID_Documents, nullptr, "Documents");
            } else if (spec == "MUSIC" || spec == "MYMUSIC" || spec == "AUDIO" || spec == "SOUND" || spec == "SOUNDS") {
                result = pickKnown(FOLDERID_Music, nullptr, "Music");
            } else if (spec == "PICTURE" || spec == "PICTURES" || spec == "MYPICTURES" || spec == "IMAGE" || spec == "IMAGES" || spec == "PHOTO" ||
                       spec == "PHOTOS" || spec == "DCIM" || spec == "CAMERA" || spec == "CAMERAROLL") {
                result = pickKnown(FOLDERID_Pictures, nullptr, "Pictures");
            } else if (spec == "VIDEO" || spec == "VIDEOS" || spec == "MYVIDEOS" || spec == "MOVIE" || spec == "MOVIES") {
                result = pickKnown(FOLDERID_Videos, nullptr, "Videos");
            } else if (spec == "DATA" || spec == "APPDATA" || spec == "APPLICATIONDATA" || spec == "PROGRAMDATA") {
                result = pickKnown(FOLDERID_RoamingAppData, "APPDATA", "AppData\\Roaming");
            } else if (spec == "LOCALDATA" || spec == "LOCALAPPDATA" || spec == "LOCALAPPLICATIONDATA" || spec == "LOCALPROGRAMDATA") {
                result = pickKnown(FOLDERID_LocalAppData, "LOCALAPPDATA", "AppData\\Local");
            } else if (spec == "COMMONPROGRAMDATA" || spec == "COMMONAPPLICATIONDATA" || spec == "COMMONAPPDATA" || spec == "COMMONDATA") {
                result = pickKnown(FOLDERID_ProgramData, "PROGRAMDATA", "");
            } else if (spec == "PROGRAMFILESX86" || spec == "PROGRAMFILES86") {
                result = pickKnown(FOLDERID_ProgramFilesX86, "PROGRAMFILES(X86)", "");
                if (result.empty()) {
                    result = pickKnown(FOLDERID_ProgramFiles, "PROGRAMFILES", "");
                }
            } else if (spec == "PROGRAMFILES" || spec == "PROGRAMFILE") {
                result = pickKnown(FOLDERID_ProgramFiles, "PROGRAMFILES", "");
            } else if (spec == "TEMP" || spec == "TMP" || spec == "TEMPORARY") {
                result = WinTempDir();
            } else if (spec == "FONT" || spec == "FONTS") {
                result = pickKnown(FOLDERID_Fonts, nullptr, "");
            } else if (spec == "USERFONT" || spec == "USERFONTS" || spec == "USER FONT") {
                result = SubDir(pickKnown(FOLDERID_LocalAppData, "LOCALAPPDATA", "AppData\\Local"), "Microsoft\\Windows\\Fonts");
            } else {
                result = pickKnown(FOLDERID_Desktop, nullptr, "Desktop");
            }
#elif defined(__APPLE__)
            if (spec == "HOME" || spec == "USER" || spec == "PROFILE" || spec == "USERPROFILE") {
                result = home;
            } else if (spec == "DESKTOP" || spec == "MYDESKTOP") {
                result = SubDir(home, "Desktop");
            } else if (spec == "DOWNLOAD" || spec == "DOWNLOADS" || spec == "MYDOWNLOADS") {
                result = SubDir(home, "Downloads");
            } else if (spec == "DOCUMENT" || spec == "DOCUMENTS" || spec == "MYDOCUMENTS" || spec == "TEXT" || spec == "MYDOCUMENT") {
                result = SubDir(home, "Documents");
            } else if (spec == "MUSIC" || spec == "MYMUSIC" || spec == "AUDIO" || spec == "SOUND" || spec == "SOUNDS") {
                result = SubDir(home, "Music");
            } else if (spec == "PICTURE" || spec == "PICTURES" || spec == "MYPICTURES" || spec == "IMAGE" || spec == "IMAGES" || spec == "PHOTO" ||
                       spec == "PHOTOS" || spec == "DCIM" || spec == "CAMERA" || spec == "CAMERAROLL") {
                result = SubDir(home, "Pictures");
            } else if (spec == "VIDEO" || spec == "VIDEOS" || spec == "MYVIDEOS" || spec == "MOVIE" || spec == "MOVIES") {
                result = SubDir(home, "Movies");
            } else if (spec == "DATA" || spec == "APPDATA" || spec == "APPLICATIONDATA" || spec == "PROGRAMDATA" || spec == "LOCALDATA" ||
                       spec == "LOCALAPPDATA" || spec == "LOCALAPPLICATIONDATA" || spec == "LOCALPROGRAMDATA") {
                result = SubDir(home, "Library/Application Support");
            } else if (spec == "COMMONPROGRAMDATA" || spec == "COMMONAPPLICATIONDATA" || spec == "COMMONAPPDATA" || spec == "COMMONDATA") {
                result = "/Library/Application Support";
            } else if (spec == "PROGRAMFILESX86" || spec == "PROGRAMFILES86" || spec == "PROGRAMFILES" || spec == "PROGRAMFILE") {
                result = "/Applications";
            } else if (spec == "TEMP" || spec == "TMP" || spec == "TEMPORARY") {
                result = EnvOr("TMPDIR", "/tmp");
            } else if (spec == "FONT" || spec == "FONTS") {
                result = "/Library/Fonts";
            } else if (spec == "USERFONT" || spec == "USERFONTS" || spec == "USER FONT") {
                result = SubDir(home, "Library/Fonts");
            } else {
                result = SubDir(home, "Desktop");
            }
#else
            if (spec == "HOME" || spec == "USER" || spec == "PROFILE" || spec == "USERPROFILE") {
                result = home;
            } else if (spec == "DESKTOP" || spec == "MYDESKTOP") {
                result = ReadXdgUserDir(home, "XDG_DESKTOP_DIR", "Desktop");
            } else if (spec == "DOWNLOAD" || spec == "DOWNLOADS" || spec == "MYDOWNLOADS") {
                result = ReadXdgUserDir(home, "XDG_DOWNLOAD_DIR", "Downloads");
            } else if (spec == "DOCUMENT" || spec == "DOCUMENTS" || spec == "MYDOCUMENTS" || spec == "TEXT" || spec == "MYDOCUMENT") {
                result = ReadXdgUserDir(home, "XDG_DOCUMENTS_DIR", "Documents");
            } else if (spec == "MUSIC" || spec == "MYMUSIC" || spec == "AUDIO" || spec == "SOUND" || spec == "SOUNDS") {
                result = ReadXdgUserDir(home, "XDG_MUSIC_DIR", "Music");
            } else if (spec == "PICTURE" || spec == "PICTURES" || spec == "MYPICTURES" || spec == "IMAGE" || spec == "IMAGES" || spec == "PHOTO" ||
                       spec == "PHOTOS" || spec == "DCIM" || spec == "CAMERA" || spec == "CAMERAROLL") {
                result = ReadXdgUserDir(home, "XDG_PICTURES_DIR", "Pictures");
            } else if (spec == "VIDEO" || spec == "VIDEOS" || spec == "MYVIDEOS" || spec == "MOVIE" || spec == "MOVIES") {
                result = ReadXdgUserDir(home, "XDG_VIDEOS_DIR", "Videos");
            } else if (spec == "DATA" || spec == "APPDATA" || spec == "APPLICATIONDATA" || spec == "PROGRAMDATA" || spec == "LOCALDATA" ||
                       spec == "LOCALAPPDATA" || spec == "LOCALAPPLICATIONDATA" || spec == "LOCALPROGRAMDATA") {
                result = EnvOr("XDG_CONFIG_HOME", SubDir(home, ".config"));
            } else if (spec == "COMMONPROGRAMDATA" || spec == "COMMONAPPLICATIONDATA" || spec == "COMMONAPPDATA" || spec == "COMMONDATA") {
                result = "/usr/share";
            } else if (spec == "PROGRAMFILESX86" || spec == "PROGRAMFILES86" || spec == "PROGRAMFILES" || spec == "PROGRAMFILE") {
                result = "/usr/bin";
            } else if (spec == "TEMP" || spec == "TMP" || spec == "TEMPORARY") {
                result = EnvOr("TMPDIR", "/tmp");
            } else if (spec == "FONT" || spec == "FONTS") {
                result = "/usr/share/fonts";
            } else if (spec == "USERFONT" || spec == "USERFONTS" || spec == "USER FONT") {
                result = SubDir(EnvOr("XDG_DATA_HOME", SubDir(home, ".local/share")), "fonts");
            } else {
                // Unknown folder specification defaults to the Desktop per QB64-PE docs.
                result = ReadXdgUserDir(home, "XDG_DESKTOP_DIR", "Desktop");
            }
#endif

            return DString(WithSeparator(result));
        }

        namespace {

            std::vector<DString> filesEnum;
            std::size_t filesEnumIndex = 0;

            bool WildcardMatches(std::string_view name, std::string_view pattern) {
                auto eqChar = [](char a, char b) -> bool {
#ifdef _WIN32
                    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
#else
                    return a == b;
#endif
                };

                std::size_t ni = 0;
                std::size_t pi = 0;
                std::size_t starIdx = std::string_view::npos;
                std::size_t matchIdx = 0;

                while (ni < name.size()) {
                    if (pi < pattern.size() && (pattern[pi] == '?' || eqChar(pattern[pi], name[ni]))) {
                        ++ni;
                        ++pi;
                    } else if (pi < pattern.size() && pattern[pi] == '*') {
                        starIdx = pi++;
                        matchIdx = ni;
                    } else if (starIdx != std::string_view::npos) {
                        pi = starIdx + 1;
                        ni = ++matchIdx;
                    } else {
                        return false;
                    }
                }
                while (pi < pattern.size() && pattern[pi] == '*') {
                    ++pi;
                }
                return pi == pattern.size();
            }

            std::vector<std::string> CollectMatchingEntries(std::string_view pattern, bool appendDirSeparator, bool includeDotDirs) {
                std::vector<std::string> results;
                std::filesystem::path dirPath = std::filesystem::current_path();
                std::string filePat(pattern);

                if (!filePat.empty()) {
                    const std::size_t lastSlash = filePat.find_last_of("/\\");
                    if (lastSlash != std::string::npos) {
                        std::string dirStr = filePat.substr(0, lastSlash + 1);
                        filePat = filePat.substr(lastSlash + 1);
                        dirPath = std::filesystem::path(dirStr);
                    }
                }

                const bool emptyOrStarDotStar = filePat.empty() || filePat == "*.*";
                if (includeDotDirs && emptyOrStarDotStar) {
#ifdef _WIN32
                    results.emplace_back(appendDirSeparator ? ".\\" : ".");
                    results.emplace_back(appendDirSeparator ? "..\\" : "..");
#else
                    results.emplace_back(appendDirSeparator ? "./" : ".");
                    results.emplace_back(appendDirSeparator ? "../" : "..");
#endif
                }
                if (filePat.empty()) {
                    filePat = "*";
                }

                std::error_code ec;
                for (const auto &entry : std::filesystem::directory_iterator(dirPath, ec)) {
                    if (ec) {
                        break;
                    }
                    std::string name = entry.path().filename().string();
                    if (WildcardMatches(name, filePat)) {
                        if (appendDirSeparator && entry.is_directory(ec)) {
#ifdef _WIN32
                            name.push_back('\\');
#else
                            name.push_back('/');
#endif
                        }
                        results.emplace_back(std::move(name));
                    }
                }
                return results;
            }

            DString NextFile() {
                if (filesEnumIndex >= filesEnum.size()) {
                    return DString("");
                }
                return filesEnum[filesEnumIndex++];
            }

        } // namespace

        DString Files() {
            return NextFile();
        }

        DString Files(std::string_view pattern) {
            filesEnum.clear();
            filesEnumIndex = 0;

            std::vector<std::string> matches = CollectMatchingEntries(pattern, false, true);
            filesEnum.reserve(matches.size());
            for (std::string &entry : matches) {
                filesEnum.emplace_back(std::move(entry));
            }

            return NextFile();
        }

        void PrintFiles(std::string_view pattern) {
            std::filesystem::path dirPath = std::filesystem::current_path();
            if (!pattern.empty()) {
                const std::size_t lastSlash = pattern.find_last_of("/\\");
                if (lastSlash != std::string_view::npos) {
                    dirPath = std::filesystem::path(pattern.substr(0, lastSlash + 1));
                }
            }
            std::error_code ec;
            if (!std::filesystem::exists(dirPath, ec) || !std::filesystem::is_directory(dirPath, ec)) {
                Error::Raise(Error::Code::PathNotFound);
                return;
            }

            std::vector<std::string> matches = CollectMatchingEntries(pattern, true, false);
            if (matches.empty()) {
                Error::Raise(Error::Code::FileNotFound);
                return;
            }
            std::sort(matches.begin(), matches.end());
            for (const std::string &entry : matches) {
                Console::Print(DString(entry), true);
            }
        }

        DString FullPath(std::string_view path) {
            std::error_code ec;
            std::filesystem::path p = std::filesystem::absolute(std::filesystem::path(path), ec);
            if (ec) {
                return DString(std::string(path));
            }
            return DString(p.string());
        }

    } // namespace FileSystem

} // namespace QBX

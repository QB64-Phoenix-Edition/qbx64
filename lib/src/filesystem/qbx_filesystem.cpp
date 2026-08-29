#include "../qbx_filesystem.hpp"
#include "../qbx_error.hpp"

#include "../qbx_boolean.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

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
                    result.push_back('/');
                }
                result.append(sub);
                return result;
            }

        } // namespace

        DString Dir(std::string_view specification) {
            const std::string spec = CanonicalSpec(specification);
            const std::string home = HomeDir();

            std::string result;

            if (spec == "HOME" || spec == "USER" || spec == "PROFILE" || spec == "USERPROFILE") {
                result = home;
            } else if (spec == "DESKTOP" || spec == "MYDESKTOP") {
                result = EnvOr("XDG_DESKTOP_DIR", SubDir(home, "Desktop"));
            } else if (spec == "DOWNLOAD" || spec == "DOWNLOADS" || spec == "MYDOWNLOADS") {
                result = EnvOr("XDG_DOWNLOAD_DIR", SubDir(home, "Downloads"));
            } else if (spec == "DOCUMENT" || spec == "DOCUMENTS" || spec == "MYDOCUMENTS" || spec == "TEXT" || spec == "MYDOCUMENT") {
                result = EnvOr("XDG_DOCUMENTS_DIR", SubDir(home, "Documents"));
            } else if (spec == "MUSIC" || spec == "MYMUSIC" || spec == "AUDIO" || spec == "SOUND" || spec == "SOUNDS") {
                result = EnvOr("XDG_MUSIC_DIR", SubDir(home, "Music"));
            } else if (spec == "PICTURE" || spec == "PICTURES" || spec == "MYPICTURES" || spec == "IMAGE" || spec == "IMAGES" || spec == "PHOTO" ||
                       spec == "PHOTOS" || spec == "DCIM" || spec == "CAMERA" || spec == "CAMERAROLL") {
                result = EnvOr("XDG_PICTURES_DIR", SubDir(home, "Pictures"));
            } else if (spec == "VIDEO" || spec == "VIDEOS" || spec == "MYVIDEOS" || spec == "MOVIE" || spec == "MOVIES") {
                result = EnvOr("XDG_VIDEOS_DIR", SubDir(home, "Videos"));
            } else if (spec == "DATA" || spec == "APPDATA" || spec == "APPLICATIONDATA" || spec == "PROGRAMDATA" || spec == "LOCALDATA" ||
                       spec == "LOCALAPPDATA" || spec == "LOCALAPPLICATIONDATA" || spec == "LOCALPROGRAMDATA") {
                result = EnvOr("XDG_CONFIG_HOME", SubDir(home, ".config"));
            } else if (spec == "COMMONPROGRAMDATA" || spec == "COMMONAPPLICATIONDATA" || spec == "COMMONAPPDATA" || spec == "COMMONDATA" ||
                       spec == "COMMONPROGRAMDATA") {
                result = EnvOr("PROGRAMDATA", "/usr/share");
            } else if (spec == "PROGRAMFILESX86" || spec == "PROGRAMFILES86") {
                result = EnvOr("PROGRAMFILES(X86)", EnvOr("PROGRAMFILES", "/usr"));
            } else if (spec == "PROGRAMFILES" || spec == "PROGRAMFILE") {
                result = EnvOr("PROGRAMFILES", "/usr");
            } else if (spec == "TEMP" || spec == "TMP" || spec == "TEMPORARY") {
                result = EnvOr("TMPDIR", EnvOr("TEMP", EnvOr("TMP", "/tmp")));
            } else if (spec == "FONT" || spec == "FONTS") {
                result = "/usr/share/fonts";
            } else if (spec == "USERFONT" || spec == "USERFONTS" || spec == "USER FONT" || spec == "USERFONT") {
                result = SubDir(EnvOr("XDG_DATA_HOME", SubDir(home, ".local/share")), "fonts");
            } else {
                // Unknown folder specification defaults to the Desktop per QB64-PE docs.
                result = EnvOr("XDG_DESKTOP_DIR", SubDir(home, "Desktop"));
            }

            return DString(WithSeparator(result));
        }

        namespace {

            std::vector<DString> filesEnum;
            std::size_t filesEnumIndex = 0;

            bool WildcardMatches(std::string_view name, std::string_view pattern) {
                if (pattern == "*") {
                    return true;
                }
                if (pattern == "*.*") {
                    return name.find('.') != std::string_view::npos;
                }
                return name == pattern;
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

            std::error_code ec;
            const std::string pat(pattern);

            if (pat.empty()) {
                filesEnum.emplace_back(".");
                filesEnum.emplace_back("..");
                for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::current_path(), ec)) {
                    if (ec) {
                        break;
                    }
                    filesEnum.emplace_back(entry.path().filename().string());
                }
            } else {
                if (pat == "*.*") {
                    filesEnum.emplace_back(".");
                    filesEnum.emplace_back("..");
                }
                for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::current_path(), ec)) {
                    if (ec) {
                        break;
                    }
                    std::string name = entry.path().filename().string();
                    if (WildcardMatches(name, pat)) {
                        filesEnum.emplace_back(std::move(name));
                    }
                }
            }

            return NextFile();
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

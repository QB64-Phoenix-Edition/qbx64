#include "../qbx_filesystem.hpp"

#include "../qbx_boolean.hpp"

#include <algorithm>
#include <cstdint>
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

    } // namespace FileSystem

} // namespace QBX

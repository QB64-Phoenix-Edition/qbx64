// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_filesystem.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace QBX {
    namespace FileSystem {

        namespace {

            bool WildcardMatch(std::string_view pattern, std::string_view name) {
                std::size_t pi = 0;
                std::size_t ni = 0;
                std::size_t star = std::string_view::npos;
                std::size_t match = 0;

                while (ni < name.size()) {
                    if (pi < pattern.size() && (pattern[pi] == '?' || pattern[pi] == name[ni])) {
                        ++pi;
                        ++ni;
                    } else if (pi < pattern.size() && pattern[pi] == '*') {
                        star = pi++;
                        match = ni;
                    } else if (star != std::string_view::npos) {
                        pi = star + 1;
                        ni = ++match;
                    } else {
                        return false;
                    }
                }

                while (pi < pattern.size() && pattern[pi] == '*') {
                    ++pi;
                }

                return pi == pattern.size();
            }

        } // namespace

        void Delete(std::string_view path) {
            std::error_code ec;
            std::string p(path);

            if (p.find('*') == std::string::npos && p.find('?') == std::string::npos) {
                std::filesystem::remove(std::filesystem::path(p), ec);
                return;
            }

            std::filesystem::path pat(p);
            std::filesystem::path dir = pat.parent_path();
            if (dir.empty()) {
                dir = std::filesystem::current_path();
            }

            std::string namePat = pat.filename().string();

            for (const auto &entry : std::filesystem::directory_iterator(dir, ec)) {
                if (ec) {
                    break;
                }
                if (entry.is_directory(ec)) {
                    continue;
                }
                std::string name = entry.path().filename().string();
                if (WildcardMatch(namePat, name)) {
                    std::error_code rec;
                    std::filesystem::remove(entry.path(), rec);
                }
            }
        }

    } // namespace FileSystem
} // namespace QBX

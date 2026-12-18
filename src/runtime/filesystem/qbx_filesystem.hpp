#pragma once

#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {
    namespace FileSystem {

        void Delete(std::string_view path);
        void ChangeDirectory(std::string_view path);
        void CreateDirectory(std::string_view path);
        void RemoveDirectory(std::string_view path);
        void Rename(std::string_view oldPath, std::string_view newPath);
        QBBool FileExists(std::string_view path);
        QBBool DirExists(std::string_view path);
        DString Dir(std::string_view specification);
        int64_t FreeFile();
        DString ReadFile(std::string_view path);
        void WriteFile(std::string_view path, std::string_view contents);
        DString Files();
        DString Files(std::string_view pattern);
        void PrintFiles(std::string_view pattern = "");
        DString FullPath(std::string_view path);
        void Bload(const char *filename, void *dst, int64_t size);
        void Bsave(const char *filename, const void *src, int64_t size);

    } // namespace FileSystem
} // namespace QBX

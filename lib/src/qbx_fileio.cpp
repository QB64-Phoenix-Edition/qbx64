#include "qbx_fileio.hpp"

#include <cstdint>
#include <fstream>
#include <ios>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace QBX {

    namespace FileIO {

        namespace {

            std::unordered_map<int64_t, std::unique_ptr<std::fstream>> openFiles;

            std::ios::openmode ToOpenMode(Mode mode) {
                switch (mode) {
                case Mode::Output:
                    return std::ios::out | std::ios::trunc;
                case Mode::Append:
                    return std::ios::out | std::ios::app;
                case Mode::Binary:
                case Mode::Random:
                    return std::ios::in | std::ios::out | std::ios::binary;
                case Mode::Input:
                default:
                    return std::ios::in;
                }
            }

            std::fstream *FindStream(int64_t fileNum) {
                auto it = openFiles.find(fileNum);
                return (it != openFiles.end() && it->second) ? it->second.get() : nullptr;
            }

        } // namespace

        void Open(int64_t fileNum, std::string_view path, Mode mode) {
            openFiles[fileNum] = std::make_unique<std::fstream>(std::string(path), ToOpenMode(mode));
        }

        void Close(int64_t fileNum) {
            auto it = openFiles.find(fileNum);
            if (it != openFiles.end()) {
                if (it->second) {
                    it->second->close();
                }
                openFiles.erase(it);
            }
        }

        void CloseAll() {
            for (auto &pair : openFiles) {
                if (pair.second) {
                    pair.second->close();
                }
            }
            openFiles.clear();
        }

        void Print(int64_t fileNum, const DString &text, bool newline) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return;
            }
            *stream << text.Data();
            if (newline) {
                *stream << std::endl;
            }
        }

        DString ReadLine(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return DString("");
            }
            std::string line;
            if (std::getline(*stream, line)) {
                return DString(line);
            }
            return DString("");
        }

        int32_t Eof(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return -1;
            }
            return static_cast<int32_t>(stream->peek() == std::char_traits<char>::eof() ? -1 : 0);
        }

        int64_t Lof(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return 0;
            }
            std::streampos current = stream->tellg();
            if (current == std::streampos(-1)) {
                return 0;
            }
            stream->seekg(0, std::ios::end);
            std::streampos size = stream->tellg();
            stream->seekg(current);
            return size == std::streampos(-1) ? 0 : static_cast<int64_t>(size);
        }

        int64_t Loc(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return 0;
            }
            std::streampos pos = stream->tellg();
            return pos == std::streampos(-1) ? 0 : static_cast<int64_t>(pos) + 1;
        }

    } // namespace FileIO

} // namespace QBX

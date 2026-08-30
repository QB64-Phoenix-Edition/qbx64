#include "../qbx_fileio.hpp"
#include "../qbx_error.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <ios>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace QBX {

    namespace FileIO {

        namespace {

            struct FileState {
                std::unique_ptr<std::fstream> stream;
                Mode mode;
                int64_t recordLen;
                std::vector<char> fieldBuffer;
                std::vector<std::pair<int64_t, DString *>> fields;
            };

            std::unordered_map<int64_t, std::unique_ptr<FileState>> openFiles;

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
                return (it != openFiles.end() && it->second && it->second->stream) ? it->second->stream.get() : nullptr;
            }

            FileState *FindFileState(int64_t fileNum) {
                auto it = openFiles.find(fileNum);
                return (it != openFiles.end() && it->second) ? it->second.get() : nullptr;
            }

        } // namespace


        void OpenLegacyMode(int64_t fileNum, std::string_view path, const DString& modeStr) {
            Mode mode = Mode::Random;
            if (modeStr.Length() > 0) {
                char c = modeStr.Data()[0];
                if (c == 'I' || c == 'i') mode = Mode::Input;
                else if (c == 'O' || c == 'o') mode = Mode::Output;
                else if (c == 'A' || c == 'a') mode = Mode::Append;
                else if (c == 'B' || c == 'b') mode = Mode::Binary;
                else if (c == 'R' || c == 'r') mode = Mode::Random;
                else QBX::Error::Raise(QBX::Error::Code::BadFileName);
            }
            Open(fileNum, path, mode);
        }

        void Open(int64_t fileNum, std::string_view path, Mode mode, int64_t recordLen) {
            auto state = std::make_unique<FileState>();
            state->stream = std::make_unique<std::fstream>(std::string(path), ToOpenMode(mode));
            state->mode = mode;
            state->recordLen = (recordLen <= 0 && mode == Mode::Random) ? 128 : recordLen;
            if (state->recordLen > 0) {
                state->fieldBuffer.resize(state->recordLen, '\0');
            }
            openFiles[fileNum] = std::move(state);
        }


        void Lock(int64_t fileNum, int64_t start, int64_t end) {
            (void)fileNum;
            (void)start;
            (void)end;
        }

        void Unlock(int64_t fileNum, int64_t start, int64_t end) {
            (void)fileNum;
            (void)start;
            (void)end;
        }

        void Close(int64_t fileNum) {
            auto it = openFiles.find(fileNum);
            if (it != openFiles.end()) {
                if (it->second && it->second->stream) {
                    it->second->stream->close();
                }
                openFiles.erase(it);
            }
        }

        void CloseAll() {
            for (auto &pair : openFiles) {
                if (pair.second && pair.second->stream) {
                    pair.second->stream->close();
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

        QBBool Eof(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return QBTrue;
            }
            return ToQBBool(stream->peek() == std::char_traits<char>::eof());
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

        namespace {
            void SeekIfRecord(FileState *state, int64_t record, bool forWrite) {
                if (!state || !state->stream || record < 0)
                    return;

                std::streamoff offset = 0;
                if (state->mode == Mode::Random) {
                    offset = static_cast<std::streamoff>((record - 1) * state->recordLen);
                } else {
                    offset = static_cast<std::streamoff>(record - 1);
                }

                if (offset < 0)
                    offset = 0;
                state->stream->seekg(offset);
                if (forWrite) {
                    state->stream->seekp(offset);
                }
            }
        } // namespace

        DString GetString(int64_t fileNum, int64_t record) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return DString("");
            }
            SeekIfRecord(FindFileState(fileNum), record, false);

            std::string data;
            constexpr std::size_t BufSize = 4096;
            char buffer[BufSize];
            while (stream->good()) {
                stream->read(buffer, static_cast<std::streamsize>(BufSize));
                std::streamsize count = stream->gcount();
                if (count > 0) {
                    data.append(buffer, static_cast<std::size_t>(count));
                }
                if (!stream->good())
                    break;
            }
            stream->clear(); // clear EOF flag so later operations can proceed
            return DString(data.data(), static_cast<int64_t>(data.size()));
        }

        void GetBytes(int64_t fileNum, void *buffer, std::size_t size, int64_t record) {
            if (!buffer || size == 0)
                return;
            std::memset(buffer, 0, size);
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return;
            }
            SeekIfRecord(FindFileState(fileNum), record, false);
            stream->read(static_cast<char *>(buffer), static_cast<std::streamsize>(size));
        }

        void PutString(int64_t fileNum, const DString &text, int64_t record) {
            PutBytes(fileNum, text.Data(), static_cast<std::size_t>(text.Length()), record);
        }

        void PutBytes(int64_t fileNum, const void *data, std::size_t size, int64_t record) {
            if (!data || size == 0)
                return;
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return;
            }
            SeekIfRecord(FindFileState(fileNum), record, true);
            stream->write(static_cast<const char *>(data), static_cast<std::streamsize>(size));
        }

        void Field(int64_t fileNum, const std::vector<std::pair<int64_t, DString *>> &fields) {
            FileState *state = FindFileState(fileNum);
            if (!state)
                return;

            state->fields = fields;
            int64_t offset = 0;
            for (auto &f : state->fields) {
                if (offset + f.first > static_cast<int64_t>(state->fieldBuffer.size())) {
                    state->fieldBuffer.resize(offset + f.first, '\0');
                }
                f.second->SetExternal(state->fieldBuffer.data() + offset, f.first);
                offset += f.first;
            }
        }

        void GetField(int64_t fileNum, int64_t record) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || state->fieldBuffer.empty())
                return;

            SeekIfRecord(state, record, false);
            std::memset(state->fieldBuffer.data(), 0, state->fieldBuffer.size());
            state->stream->read(state->fieldBuffer.data(), state->recordLen > 0 ? state->recordLen : state->fieldBuffer.size());
        }

        void PutField(int64_t fileNum, int64_t record) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || state->fieldBuffer.empty())
                return;

            SeekIfRecord(state, record, true);
            state->stream->write(state->fieldBuffer.data(), state->recordLen > 0 ? state->recordLen : state->fieldBuffer.size());
        }
    } // namespace FileIO

} // namespace QBX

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

        void OpenLegacyMode(int64_t fileNum, std::string_view path, const DString &modeStr) {
            Mode mode = Mode::Random;
            if (modeStr.Length() > 0) {
                char c = modeStr.Data()[0];
                if (c == 'I' || c == 'i')
                    mode = Mode::Input;
                else if (c == 'O' || c == 'o')
                    mode = Mode::Output;
                else if (c == 'A' || c == 'a')
                    mode = Mode::Append;
                else if (c == 'B' || c == 'b')
                    mode = Mode::Binary;
                else if (c == 'R' || c == 'r')
                    mode = Mode::Random;
                else
                    QBX::Error::Raise(QBX::Error::Code::BadFileName);
            }
            Open(fileNum, path, mode);
        }

        void Open(int64_t fileNum, std::string_view path, Mode mode, int64_t recordLen) {
            auto state = std::make_unique<FileState>();
            auto openmode = ToOpenMode(mode);
            std::string pathStr(path);
            state->stream = std::make_unique<std::fstream>(pathStr, openmode);
            if (!state->stream->is_open() && (mode == Mode::Binary || mode == Mode::Random)) {
                // In BASIC, opening in BINARY or RANDOM mode creates the file if it does not exist.
                std::ofstream create(pathStr, std::ios::out | std::ios::binary | std::ios::app);
                create.close();
                state->stream = std::make_unique<std::fstream>(pathStr, openmode);
            }
            if (!state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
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
            stream->flush();
            auto pos = stream->tellp();
            if (pos != std::streampos(-1)) {
                stream->seekg(pos);
            }
        }

        DString ReadLine(int64_t fileNum) {
            std::fstream *stream = FindStream(fileNum);
            if (!stream) {
                return DString("");
            }
            std::string line;
            if (std::getline(*stream, line)) {
                auto pos = stream->tellg();
                if (pos != std::streampos(-1)) {
                    stream->seekp(pos);
                }
                return DString(line);
            }
            return DString("");
        }

        QBBool Eof(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return QBTrue;
            }
            std::fstream *stream = state->stream.get();
            return ToQBBool(stream->peek() == std::char_traits<char>::eof());
        }

        int64_t Lof(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            std::fstream *stream = state->stream.get();
            stream->flush();
            auto stateFlags = stream->rdstate();
            stream->clear();
            std::streampos curG = stream->tellg();
            std::streampos curP = stream->tellp();
            stream->seekg(0, std::ios::end);
            std::streampos endPos = stream->tellg();
            if (curG != std::streampos(-1)) {
                stream->seekg(curG);
            }
            if (curP != std::streampos(-1)) {
                stream->seekp(curP);
            }
            stream->setstate(stateFlags);
            return endPos == std::streampos(-1) ? 0 : static_cast<int64_t>(endPos);
        }

        int64_t Loc(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            std::fstream *stream = state->stream.get();
            std::streampos pos = stream->tellg();
            if (pos == std::streampos(-1)) {
                pos = stream->tellp();
            }
            if (pos == std::streampos(-1)) {
                return 0;
            }
            int64_t byteOffset = static_cast<int64_t>(pos);
            if (state->mode == Mode::Random) {
                if (state->recordLen <= 0) {
                    return 0;
                }
                return byteOffset / state->recordLen;
            }
            return byteOffset;
        }

        void Seek(int64_t fileNum, int64_t position) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            if (position <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
            std::streamoff offset = 0;
            if (state->mode == Mode::Random) {
                offset = static_cast<std::streamoff>((position - 1) * state->recordLen);
            } else {
                offset = static_cast<std::streamoff>(position - 1);
            }
            if (offset < 0) {
                offset = 0;
            }
            state->stream->clear();
            state->stream->seekg(offset);
            state->stream->seekp(offset);
        }

        int64_t Seek(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            std::fstream *stream = state->stream.get();
            std::streampos pos = stream->tellg();
            if (pos == std::streampos(-1)) {
                pos = stream->tellp();
            }
            if (pos == std::streampos(-1)) {
                return 1;
            }
            int64_t byteOffset = static_cast<int64_t>(pos);
            if (state->mode == Mode::Random) {
                if (state->recordLen <= 0) {
                    return 1;
                }
                return (byteOffset / state->recordLen) + 1;
            }
            return byteOffset + 1;
        }

        DString InputString(int64_t count, int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }
            if (state->mode == Mode::Output || state->mode == Mode::Append) {
                Error::Raise(Error::Code::BadFileMode);
                return DString("");
            }
            if (count <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return DString("");
            }

            std::fstream *stream = state->stream.get();
            if (stream->peek() == std::char_traits<char>::eof() || !stream->good()) {
                Error::Raise(Error::Code::InputPastEndOfFile);
                return DString("");
            }

            std::string result(static_cast<std::size_t>(count), '\0');
            stream->read(result.data(), static_cast<std::streamsize>(count));
            std::streamsize bytesRead = stream->gcount();
            auto pos = stream->tellg();
            if (pos != std::streampos(-1)) {
                stream->seekp(pos);
            }
            if (bytesRead < static_cast<std::streamsize>(count)) {
                result.resize(static_cast<std::size_t>(bytesRead));
                stream->clear();
                Error::Raise(Error::Code::InputPastEndOfFile);
            }
            return DString(result.data(), static_cast<int64_t>(result.size()));
        }

        void Ioctl(int64_t fileNum, const DString &cmd) {
            (void)cmd;
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            Error::Raise(Error::Code::FeatureRemoved);
        }

        DString IoctlString(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || !state->stream->is_open()) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }
            Error::Raise(Error::Code::FeatureRemoved);
            return DString("");
        }

        namespace {
            void SeekIfRecord(FileState *state, int64_t record, bool forWrite) {
                (void)forWrite;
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
                state->stream->clear();
                state->stream->seekg(offset);
                state->stream->seekp(offset);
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
            auto pos = stream->tellg();
            if (pos != std::streampos(-1)) {
                stream->seekp(pos);
            }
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
            auto pos = stream->tellg();
            if (pos != std::streampos(-1)) {
                stream->seekp(pos);
            }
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
            stream->flush();
            auto pos = stream->tellp();
            if (pos != std::streampos(-1)) {
                stream->seekg(pos);
            }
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
            auto pos = state->stream->tellg();
            if (pos != std::streampos(-1)) {
                state->stream->seekp(pos);
            }
        }

        void PutField(int64_t fileNum, int64_t record) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->stream || state->fieldBuffer.empty())
                return;

            SeekIfRecord(state, record, true);
            state->stream->write(state->fieldBuffer.data(), state->recordLen > 0 ? state->recordLen : state->fieldBuffer.size());
            state->stream->flush();
            auto pos = state->stream->tellp();
            if (pos != std::streampos(-1)) {
                state->stream->seekg(pos);
            }
        }
    } // namespace FileIO

} // namespace QBX

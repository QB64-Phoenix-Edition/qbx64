// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_fileio.hpp"
#include "diagnostics/qbx_error.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <io.h>
#    include <share.h>
#    include <windows.h>
#else
#    include <cerrno>
#    include <fcntl.h>
#    include <sys/stat.h>
#    include <unistd.h>
#endif

namespace QBX {

    namespace FileIO {

        namespace {

            struct LockRange {
                int64_t start = 0;
                int64_t end = 0;
                uint64_t byteOffset = 0;
                uint64_t byteCount = 0;
            };

            bool RawUnlock(int fd, uint64_t byteOffset, uint64_t byteCount) {
                if (fd < 0) {
                    return false;
                }
#ifdef _WIN32
                HANDLE hFile = reinterpret_cast<HANDLE>(_get_osfhandle(fd));
                if (hFile == INVALID_HANDLE_VALUE) {
                    return false;
                }
                DWORD offsetLow = static_cast<DWORD>(byteOffset & 0xFFFFFFFF);
                DWORD offsetHigh = static_cast<DWORD>((byteOffset >> 32) & 0xFFFFFFFF);
                DWORD countLow = static_cast<DWORD>(byteCount & 0xFFFFFFFF);
                DWORD countHigh = static_cast<DWORD>((byteCount >> 32) & 0xFFFFFFFF);
                return UnlockFile(hFile, offsetLow, offsetHigh, countLow, countHigh) != 0;
#else
                struct flock fl = {};
                fl.l_type = F_UNLCK;
                fl.l_whence = SEEK_SET;
                fl.l_start = static_cast<off_t>(byteOffset);
                fl.l_len = static_cast<off_t>(byteCount);
#    ifdef F_OFD_SETLK
                fl.l_pid = 0;
                if (fcntl(fd, F_OFD_SETLK, &fl) != -1) {
                    return true;
                }
                if (errno != EINVAL) {
                    return false;
                }
#    endif
                return fcntl(fd, F_SETLK, &fl) != -1;
#endif
            }

            bool RawLock(int fd, uint64_t byteOffset, uint64_t byteCount, int &outErr) {
                outErr = 0;
                if (fd < 0) {
                    return false;
                }
#ifdef _WIN32
                HANDLE hFile = reinterpret_cast<HANDLE>(_get_osfhandle(fd));
                if (hFile == INVALID_HANDLE_VALUE) {
                    return false;
                }
                DWORD offsetLow = static_cast<DWORD>(byteOffset & 0xFFFFFFFF);
                DWORD offsetHigh = static_cast<DWORD>((byteOffset >> 32) & 0xFFFFFFFF);
                DWORD countLow = static_cast<DWORD>(byteCount & 0xFFFFFFFF);
                DWORD countHigh = static_cast<DWORD>((byteCount >> 32) & 0xFFFFFFFF);
                if (!LockFile(hFile, offsetLow, offsetHigh, countLow, countHigh)) {
                    outErr = static_cast<int>(GetLastError());
                    return false;
                }
                return true;
#else
                struct flock fl = {};
                fl.l_type = F_WRLCK;
                fl.l_whence = SEEK_SET;
                fl.l_start = static_cast<off_t>(byteOffset);
                fl.l_len = static_cast<off_t>(byteCount);
#    ifdef F_OFD_SETLK
                fl.l_pid = 0;
                if (fcntl(fd, F_OFD_SETLK, &fl) != -1) {
                    return true;
                }
                if (errno != EINVAL) {
                    outErr = errno;
                    return false;
                }
#    endif
                if (fcntl(fd, F_SETLK, &fl) == -1) {
                    outErr = errno;
                    return false;
                }
                return true;
#endif
            }

            struct FileState {
                FILE *file = nullptr;
                Mode mode = Mode::Input;
                AccessMode accessMode = AccessMode::Default;
                ShareMode shareMode = ShareMode::Default;
                std::string normalizedPath;
                int64_t recordLen = -1;
                std::vector<char> fieldBuffer;
                std::vector<std::pair<int64_t, DString *>> fields;
                std::vector<LockRange> activeLocks;

                [[nodiscard]] bool CanRead() const {
                    if (accessMode == AccessMode::Write) {
                        return false;
                    }
                    return mode == Mode::Input || mode == Mode::Random || mode == Mode::Binary || accessMode == AccessMode::Read ||
                           accessMode == AccessMode::ReadWrite;
                }

                [[nodiscard]] bool CanWrite() const {
                    if (accessMode == AccessMode::Read) {
                        return false;
                    }
                    return mode != Mode::Input;
                }

                ~FileState() {
                    if (file) {
                        int fd = GetFileDescriptor();
                        if (fd >= 0) {
                            for (const auto &lr : activeLocks) {
                                RawUnlock(fd, lr.byteOffset, lr.byteCount);
                            }
                        }
                        activeLocks.clear();
                        std::fclose(file);
                        file = nullptr;
                    }
                }

                [[nodiscard]] int GetFileDescriptor() const {
                    if (!file) {
                        return -1;
                    }
#ifdef _WIN32
                    return _fileno(file);
#else
                    return fileno(file);
#endif
                }

                [[nodiscard]] int64_t Tell() const {
                    if (!file) {
                        return -1;
                    }
#ifdef _WIN32
                    return _ftelli64(file);
#else
                    return ftello(file);
#endif
                }

                bool Seek(int64_t offset, int origin) {
                    if (!file) {
                        return false;
                    }
#ifdef _WIN32
                    return _fseeki64(file, offset, origin) == 0;
#else
                    return fseeko(file, offset, origin) == 0;
#endif
                }

                [[nodiscard]] int64_t GetLength() const {
                    if (!file) {
                        return 0;
                    }
                    int fd = GetFileDescriptor();
#ifdef _WIN32
                    if (fd >= 0) {
                        int64_t len = _filelengthi64(fd);
                        if (len >= 0) {
                            return len;
                        }
                    }
#else
                    if (fd >= 0) {
                        struct stat st;
                        if (fstat(fd, &st) == 0) {
                            return static_cast<int64_t>(st.st_size);
                        }
                    }
#endif
                    int64_t cur = Tell();
                    if (const_cast<FileState *>(this)->Seek(0, SEEK_END)) {
                        int64_t endPos = Tell();
                        if (cur >= 0) {
                            const_cast<FileState *>(this)->Seek(cur, SEEK_SET);
                        }
                        return endPos >= 0 ? endPos : 0;
                    }
                    return 0;
                }
            };

            std::unordered_map<int64_t, std::unique_ptr<FileState>> openFiles;

            bool IsUnsupportedLegacyDevice(std::string_view path) {
                while (!path.empty() && (path.front() == ' ' || path.front() == '\t')) {
                    path.remove_prefix(1);
                }
                while (!path.empty() && (path.back() == ' ' || path.back() == '\t')) {
                    path.remove_suffix(1);
                }
                if (path.empty()) {
                    return false;
                }
                std::string upper;
                upper.reserve(path.size());
                for (char ch : path) {
                    upper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
                }
                if (upper == "KYBD:" || upper == "CONS:" || upper == "SCRN:") {
                    return true;
                }
                if (upper.rfind("COM", 0) == 0 || upper.rfind("LPT", 0) == 0) {
                    const std::size_t colonPos = upper.find(':');
                    if (colonPos == 4 && std::isdigit(static_cast<unsigned char>(upper[3]))) {
                        return true;
                    }
                }
                return false;
            }

            std::string NormalizeFilePath(std::string_view path) {
                std::error_code ec;
                std::filesystem::path p(reinterpret_cast<const char8_t *>(path.data()), reinterpret_cast<const char8_t *>(path.data() + path.size()));
                auto abs = std::filesystem::weakly_canonical(p, ec);
                std::string s = ec ? p.lexically_normal().string() : abs.string();
#ifdef _WIN32
                std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
#endif
                return s;
            }

            FILE *OpenFileWithShare(std::string_view path, const char *mode, ShareMode shareMode) {
#ifdef _WIN32
                std::filesystem::path p(reinterpret_cast<const char8_t *>(path.data()), reinterpret_cast<const char8_t *>(path.data() + path.size()));
                std::wstring wmode(mode, mode + std::strlen(mode));
                int shflag = _SH_DENYNO;
                switch (shareMode) {
                case ShareMode::LockRead:
                    shflag = _SH_DENYRD;
                    break;
                case ShareMode::LockWrite:
                    shflag = _SH_DENYWR;
                    break;
                case ShareMode::LockReadWrite:
                    shflag = _SH_DENYRW;
                    break;
                case ShareMode::Default:
                case ShareMode::Shared:
                default:
                    shflag = _SH_DENYNO;
                    break;
                }
                return _wfsopen(p.c_str(), wmode.c_str(), shflag);
#else
                (void)shareMode;
                std::string pathStr(path);
                return std::fopen(pathStr.c_str(), mode);
#endif
            }

            FileState *FindFileState(int64_t fileNum) {
                auto it = openFiles.find(fileNum);
                return (it != openFiles.end() && it->second) ? it->second.get() : nullptr;
            }

#ifndef _WIN32
            bool SameUnderlyingFile(int fdA, int fdB) {
                if (fdA < 0 || fdB < 0) {
                    return false;
                }
                struct stat stA = {};
                struct stat stB = {};
                if (fstat(fdA, &stA) != 0 || fstat(fdB, &stB) != 0) {
                    return false;
                }
                return stA.st_dev == stB.st_dev && stA.st_ino == stB.st_ino;
            }

            bool ByteRangesOverlap(uint64_t offA, uint64_t countA, uint64_t offB, uint64_t countB) {
                const uint64_t endA =
                    (countA == 0 || offA > std::numeric_limits<uint64_t>::max() - countA) ? std::numeric_limits<uint64_t>::max() : (offA + countA);
                const uint64_t endB =
                    (countB == 0 || offB > std::numeric_limits<uint64_t>::max() - countB) ? std::numeric_limits<uint64_t>::max() : (offB + countB);
                return offA < endB && offB < endA;
            }
#endif

        } // namespace

        void OpenLegacyMode(int64_t fileNum, std::string_view path, const DString &modeStr, int64_t recordLen, bool hasRecordLen) {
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
                else {
                    QBX::Error::Raise(QBX::Error::Code::BadFileName);
                    return;
                }
            }
            Open(fileNum, path, mode, recordLen, hasRecordLen);
        }

        void Open(int64_t fileNum, std::string_view path, Mode mode, int64_t recordLen, bool hasRecordLen, AccessMode accessMode, ShareMode shareMode) {
            if (IsUnsupportedLegacyDevice(path)) {
                Error::Raise(Error::Code::FeatureUnavailable);
                return;
            }
            if (fileNum <= 0) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            if (openFiles.find(fileNum) != openFiles.end()) {
                Error::Raise(Error::Code::FileAlreadyOpen);
                return;
            }
            if (hasRecordLen && recordLen <= 0) {
                Error::Raise(Error::Code::BadRecordLength);
                return;
            }
            if ((accessMode == AccessMode::Read && (mode == Mode::Output || mode == Mode::Append)) ||
                (accessMode == AccessMode::Write && mode == Mode::Input)) {
                Error::Raise(Error::Code::PathFileAccessError);
                return;
            }

            const std::string normPath = NormalizeFilePath(path);
            const bool wantRead =
                (mode == Mode::Input || mode == Mode::Random || mode == Mode::Binary || accessMode == AccessMode::Read || accessMode == AccessMode::ReadWrite);
            const bool wantWrite = (accessMode != AccessMode::Read && mode != Mode::Input);
            for (const auto &[otherNum, otherState] : openFiles) {
                (void)otherNum;
                if (!otherState || otherState->normalizedPath != normPath) {
                    continue;
                }
                const bool otherLocksRead = (otherState->shareMode == ShareMode::LockRead || otherState->shareMode == ShareMode::LockReadWrite);
                const bool otherLocksWrite = (otherState->shareMode == ShareMode::LockWrite || otherState->shareMode == ShareMode::LockReadWrite);
                const bool newLocksRead = (shareMode == ShareMode::LockRead || shareMode == ShareMode::LockReadWrite);
                const bool newLocksWrite = (shareMode == ShareMode::LockWrite || shareMode == ShareMode::LockReadWrite);
                if ((otherLocksRead && wantRead) || (otherLocksWrite && wantWrite) || (newLocksRead && otherState->CanRead()) ||
                    (newLocksWrite && otherState->CanWrite())) {
                    Error::Raise(Error::Code::PermissionDenied);
                    return;
                }
            }

            auto state = std::make_unique<FileState>();
            FILE *fp = nullptr;
            switch (mode) {
            case Mode::Input:
                fp = OpenFileWithShare(path, (accessMode == AccessMode::ReadWrite) ? "r+b" : "rb", shareMode);
                break;
            case Mode::Output:
                fp = OpenFileWithShare(path, "wb+", shareMode);
                break;
            case Mode::Append:
                fp = OpenFileWithShare(path, "ab+", shareMode);
                break;
            case Mode::Binary:
            case Mode::Random:
                if (accessMode == AccessMode::Read) {
                    fp = OpenFileWithShare(path, "rb", shareMode);
                } else {
                    fp = OpenFileWithShare(path, "r+b", shareMode);
                    if (!fp) {
                        fp = OpenFileWithShare(path, "w+b", shareMode);
                    }
                }
                break;
            }
            if (!fp) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            state->file = fp;
            state->mode = mode;
            state->accessMode = accessMode;
            state->shareMode = shareMode;
            state->normalizedPath = normPath;
            state->recordLen = (recordLen <= 0 && mode == Mode::Random) ? 128 : recordLen;
            if (state->recordLen > 0) {
                state->fieldBuffer.resize(state->recordLen, '\0');
            }
            openFiles[fileNum] = std::move(state);
        }

        void Lock(int64_t fileNum, int64_t start, int64_t end) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }

            // If sequential file, LOCK affects the entire file regardless of range arguments
            if (state->mode == Mode::Input || state->mode == Mode::Output || state->mode == Mode::Append) {
                start = 0;
                end = 0;
            } else {
                // Normalize unspecified bounds
                if (start == 0 && end == 0) {
                    // Whole file
                } else if (start != 0 && end == 0) {
                    // Single record
                    end = start;
                } else if (start == 0 && end != 0) {
                    // 1 TO end
                    start = 1;
                }
                // Validate record range
                if (start != 0 || end != 0) {
                    if (start < 1 || end < start) {
                        Error::Raise(Error::Code::BadRecordNumber);
                        return;
                    }
                }
            }

            // QuickBASIC check: duplicate lock on the same range for this handle
            for (const auto &lr : state->activeLocks) {
                if (lr.start == start && lr.end == end) {
                    Error::Raise(Error::Code::PermissionDenied);
                    return;
                }
            }

            uint64_t byteOffset = 0;
            uint64_t byteCount = 0;
            if (start == 0 && end == 0) {
                byteOffset = 0;
#ifdef _WIN32
                byteCount = 0xFFFFFFFFFFFFFFFFULL;
#else
                byteCount = 0;
#endif
            } else if (state->mode == Mode::Random) {
                int64_t rLen = state->recordLen > 0 ? state->recordLen : 128;
                byteOffset = static_cast<uint64_t>((start - 1) * rLen);
                byteCount = static_cast<uint64_t>((end - start + 1) * rLen);
            } else { // Binary
                byteOffset = static_cast<uint64_t>(start - 1);
                byteCount = static_cast<uint64_t>(end - start + 1);
            }

#ifndef _WIN32
            // POSIX fcntl(F_SETLK) locks are per-process rather than per-handle, and
            // non-OFD fallbacks do not conflict across distinct handles in the same process.
            const int curFd = state->GetFileDescriptor();
            for (const auto &[otherNum, otherState] : openFiles) {
                if (otherNum == fileNum || !otherState) {
                    continue;
                }
                if (!SameUnderlyingFile(curFd, otherState->GetFileDescriptor())) {
                    continue;
                }
                for (const auto &otherLock : otherState->activeLocks) {
                    if (ByteRangesOverlap(byteOffset, byteCount, otherLock.byteOffset, otherLock.byteCount)) {
                        Error::Raise(Error::Code::PermissionDenied);
                        return;
                    }
                }
            }
#endif

            int err = 0;
            if (!RawLock(state->GetFileDescriptor(), byteOffset, byteCount, err)) {
#ifdef _WIN32
                if (err == ERROR_LOCK_VIOLATION || err == ERROR_ACCESS_DENIED || err == ERROR_SHARING_VIOLATION) {
                    Error::Raise(Error::Code::PermissionDenied);
                } else {
                    Error::Raise(Error::Code::DeviceIoError);
                }
#else
                if (err == EACCES || err == EAGAIN) {
                    Error::Raise(Error::Code::PermissionDenied);
                } else {
                    Error::Raise(Error::Code::DeviceIoError);
                }
#endif
                return;
            }

            state->activeLocks.push_back(LockRange{start, end, byteOffset, byteCount});
        }

        void Unlock(int64_t fileNum, int64_t start, int64_t end) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }

            // If sequential file, UNLOCK affects the entire file regardless of range arguments
            if (state->mode == Mode::Input || state->mode == Mode::Output || state->mode == Mode::Append) {
                start = 0;
                end = 0;
            } else {
                // Normalize unspecified bounds
                if (start == 0 && end == 0) {
                    // Whole file
                } else if (start != 0 && end == 0) {
                    // Single record
                    end = start;
                } else if (start == 0 && end != 0) {
                    // 1 TO end
                    start = 1;
                }
                // Validate record range
                if (start != 0 || end != 0) {
                    if (start < 1 || end < start) {
                        Error::Raise(Error::Code::BadRecordNumber);
                        return;
                    }
                }
            }

            // QuickBASIC exact-matching pairs rule
            auto it =
                std::find_if(state->activeLocks.begin(), state->activeLocks.end(), [&](const LockRange &lr) { return lr.start == start && lr.end == end; });
            if (it == state->activeLocks.end()) {
                Error::Raise(Error::Code::PermissionDenied);
                return;
            }

            if (!RawUnlock(state->GetFileDescriptor(), it->byteOffset, it->byteCount)) {
#ifdef _WIN32
                DWORD err = GetLastError();
                if (err == ERROR_NOT_LOCKED || err == ERROR_ACCESS_DENIED || err == ERROR_LOCK_VIOLATION) {
                    Error::Raise(Error::Code::PermissionDenied);
                } else {
                    Error::Raise(Error::Code::DeviceIoError);
                }
#else
                if (errno == EACCES || errno == EAGAIN) {
                    Error::Raise(Error::Code::PermissionDenied);
                } else {
                    Error::Raise(Error::Code::DeviceIoError);
                }
#endif
                return;
            }

            state->activeLocks.erase(it);
        }

        void Close(int64_t fileNum) {
            auto it = openFiles.find(fileNum);
            if (it != openFiles.end()) {
                openFiles.erase(it);
            }
        }

        void CloseAll() {
            openFiles.clear();
        }

        bool IsOpen(int64_t fileNum) {
            return openFiles.find(fileNum) != openFiles.end();
        }

        void Print(int64_t fileNum, const DString &text, bool newline) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                return;
            }
            if (!state->CanWrite()) {
                Error::Raise(Error::Code::BadFileMode);
                return;
            }
            if (text.Length() > 0) {
                std::fwrite(text.Data(), 1, static_cast<std::size_t>(text.Length()), state->file);
            }
            if (newline) {
#ifdef _WIN32
                std::fputs("\r\n", state->file);
#else
                std::fputc('\n', state->file);
#endif
            }
            std::fflush(state->file);
        }

        DString ReadLine(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                return DString("");
            }
            if (!state->CanRead()) {
                Error::Raise(Error::Code::BadFileMode);
                return DString("");
            }
            std::string line;
            int c;
            while ((c = std::fgetc(state->file)) != EOF) {
                if (c == '\n') {
                    break;
                }
                line.push_back(static_cast<char>(c));
            }
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return DString(line);
        }

        QBBool Eof(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return QBTrue;
            }
            int c = std::fgetc(state->file);
            if (c == EOF) {
                return QBTrue;
            }
            std::ungetc(c, state->file);
            return QBFalse;
        }

        int64_t Lof(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            std::fflush(state->file);
            return state->GetLength();
        }

        int64_t Loc(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            int64_t byteOffset = state->Tell();
            if (byteOffset < 0) {
                return 0;
            }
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
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            if (position <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
            int64_t offset = 0;
            if (state->mode == Mode::Random) {
                offset = (position - 1) * state->recordLen;
            } else {
                offset = position - 1;
            }
            if (offset < 0) {
                offset = 0;
            }
            state->Seek(offset, SEEK_SET);
        }

        int64_t Seek(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            int64_t byteOffset = state->Tell();
            if (byteOffset < 0) {
                return 1;
            }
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
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }
            if (!state->CanRead()) {
                Error::Raise(Error::Code::BadFileMode);
                return DString("");
            }
            if (count <= 0) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return DString("");
            }

            int c = std::fgetc(state->file);
            if (c == EOF) {
                Error::Raise(Error::Code::InputPastEndOfFile);
                return DString("");
            }
            std::ungetc(c, state->file);

            std::string result(static_cast<std::size_t>(count), '\0');
            std::size_t bytesRead = std::fread(result.data(), 1, static_cast<std::size_t>(count), state->file);
            if (bytesRead < static_cast<std::size_t>(count)) {
                result.resize(bytesRead);
                Error::Raise(Error::Code::InputPastEndOfFile);
            }
            return DString(result.data(), static_cast<int64_t>(result.size()));
        }

        void Ioctl(int64_t fileNum, const DString &cmd) {
            (void)cmd;
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return;
            }
            Error::Raise(Error::Code::FeatureRemoved);
        }

        DString IoctlString(int64_t fileNum) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return DString("");
            }
            Error::Raise(Error::Code::FeatureRemoved);
            return DString("");
        }

        int64_t FileAttr(int64_t fileNum, int64_t attribute) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                Error::Raise(Error::Code::BadFileNameOrNumber);
                return 0;
            }
            if (attribute == 1) {
                switch (state->mode) {
                case Mode::Input:
                    return 1;
                case Mode::Output:
                    return 2;
                case Mode::Random:
                    return 4;
                case Mode::Append:
                    return 8;
                case Mode::Binary:
                    return 32;
                }
                return 0;
            }
            if (attribute == 2) {
                int fd = state->GetFileDescriptor();
                return static_cast<int64_t>(fd);
            }
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        namespace {
            void SeekIfRecord(FileState *state, int64_t record, bool forWrite) {
                (void)forWrite;
                if (!state || !state->file || record < 0)
                    return;

                int64_t offset = 0;
                if (state->mode == Mode::Random) {
                    offset = (record - 1) * state->recordLen;
                } else {
                    offset = record - 1;
                }

                if (offset < 0)
                    offset = 0;
                state->Seek(offset, SEEK_SET);
            }
        } // namespace

        DString GetString(int64_t fileNum, int64_t record) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file) {
                return DString("");
            }
            if (!state->CanRead()) {
                Error::Raise(Error::Code::BadFileMode);
                return DString("");
            }
            SeekIfRecord(state, record, false);

            std::string data;
            constexpr std::size_t BufSize = 4096;
            char buffer[BufSize];
            while (true) {
                std::size_t count = std::fread(buffer, 1, BufSize, state->file);
                if (count > 0) {
                    data.append(buffer, count);
                }
                if (count < BufSize) {
                    break;
                }
            }
            return DString(data.data(), static_cast<int64_t>(data.size()));
        }

        void GetBytes(int64_t fileNum, void *buffer, std::size_t size, int64_t record) {
            if (!buffer || size == 0)
                return;
            std::memset(buffer, 0, size);
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file)
                return;
            if (!state->CanRead()) {
                Error::Raise(Error::Code::BadFileMode);
                return;
            }
            SeekIfRecord(state, record, false);
            std::fread(buffer, 1, size, state->file);
        }

        void PutString(int64_t fileNum, const DString &text, int64_t record) {
            PutBytes(fileNum, text.Data(), static_cast<std::size_t>(text.Length()), record);
        }

        void PutBytes(int64_t fileNum, const void *data, std::size_t size, int64_t record) {
            if (!data || size == 0)
                return;
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file)
                return;
            if (!state->CanWrite()) {
                Error::Raise(Error::Code::BadFileMode);
                return;
            }
            SeekIfRecord(state, record, true);
            std::fwrite(data, 1, size, state->file);
            std::fflush(state->file);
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
            if (!state || !state->file || state->fieldBuffer.empty())
                return;
            if (!state->CanRead()) {
                Error::Raise(Error::Code::BadFileMode);
                return;
            }

            SeekIfRecord(state, record, false);
            std::memset(state->fieldBuffer.data(), 0, state->fieldBuffer.size());
            std::size_t toRead = state->recordLen > 0 ? static_cast<std::size_t>(state->recordLen) : state->fieldBuffer.size();
            std::fread(state->fieldBuffer.data(), 1, toRead, state->file);
        }

        void PutField(int64_t fileNum, int64_t record) {
            FileState *state = FindFileState(fileNum);
            if (!state || !state->file || state->fieldBuffer.empty())
                return;
            if (!state->CanWrite()) {
                Error::Raise(Error::Code::BadFileMode);
                return;
            }

            SeekIfRecord(state, record, true);
            std::size_t toWrite = state->recordLen > 0 ? static_cast<std::size_t>(state->recordLen) : state->fieldBuffer.size();
            std::fwrite(state->fieldBuffer.data(), 1, toWrite, state->file);
            std::fflush(state->file);
        }
    } // namespace FileIO

} // namespace QBX

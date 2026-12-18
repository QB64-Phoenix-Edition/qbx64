#pragma once

#include "array/qbx_array.hpp"
#include "string/qbx_string.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

namespace QBX {
    struct type_mem_block;
    template <uint32_t N> struct SBit;
    template <uint32_t N> struct UBit;

    namespace System {

        // Thrown by End() / SYSTEM / END to unwind the qbx_main stack and let
        // the main thread drive graceful shutdown instead of calling std::exit
        // from the program thread (which races with main-thread cleanup).
        class EndException {
          public:
            int32_t exitCode = 0;

            explicit EndException(int32_t code = 0) : exitCode(code) {}
        };

        // Thrown by RUN (bare or with line number) to unwind the procedure call stack
        // back to qbx_main() without leaking stack frames or resources.
        class RunRestartException {
          public:
            int32_t targetLabelId = 0; // 0 = first statement of main module; >0 = label ID

            explicit RunRestartException(int32_t labelId = 0) : targetLabelId(labelId) {}
        };

        void End(int32_t exitCode = 0);
        void System(int32_t exitCode = 0);
        void Stop();
        int64_t CommandCount();
        DString Command();
        DString CommandArg(int64_t index);
        DString CurrentDirectory();
        void InitializeStartDirectory();
        DString StartDirectory();
        float Fre(double arg = 0.0);
        float Fre(const DString &arg);
        DString OperatingSystem();
        DString Clipboard();
        void SetClipboard(const DString &text);
        int64_t ClipboardImage();
        void SetClipboardImage(int64_t handle);
        std::string GetEnv(const std::string &name);
        void SetEnv(const std::string &expr);
        int64_t EnvironmentCount();
        void RunProgram(const DString &filespec, const DString &params = DString(""));
        void Chain(const DString &moduleName, const DString &params = DString(""));
        int64_t Exit();
        bool CheckExit();

        using CommonSerializerFn = void (*)(std::vector<uint8_t> &out);
        using CommonDeserializerFn = void (*)(const uint8_t *data, std::size_t size);
        void RegisterCommonHandlers(CommonSerializerFn serializer, CommonDeserializerFn deserializer);
        void LoadChainCommon();

        namespace CommonIO {
            template <typename T> struct IsFString : std::false_type {};

            template <std::size_t N> struct IsFString<QBX::FString<N>> : std::true_type {};

            template <typename T> struct IsDArray : std::false_type {};

            template <typename T> struct IsDArray<QBX::DArray<T>> : std::true_type {};

            template <typename T> struct IsStdArray : std::false_type {};

            template <typename T, std::size_t N> struct IsStdArray<std::array<T, N>> : std::true_type {};

            template <typename T> struct IsBitType : std::false_type {};

            template <uint32_t N> struct IsBitType<QBX::SBit<N>> : std::true_type {};

            template <uint32_t N> struct IsBitType<QBX::UBit<N>> : std::true_type {};

            inline void AppendU32(std::vector<uint8_t> &out, uint32_t v) {
                const uint8_t bytes[4] = {
                    static_cast<uint8_t>(v & 0xFFu),
                    static_cast<uint8_t>((v >> 8) & 0xFFu),
                    static_cast<uint8_t>((v >> 16) & 0xFFu),
                    static_cast<uint8_t>((v >> 24) & 0xFFu),
                };
                out.insert(out.end(), bytes, bytes + 4);
            }

            inline void AppendU64(std::vector<uint8_t> &out, uint64_t v) {
                AppendU32(out, static_cast<uint32_t>(v & 0xFFFFFFFFULL));
                AppendU32(out, static_cast<uint32_t>((v >> 32) & 0xFFFFFFFFULL));
            }

            inline bool ReadU32(const uint8_t *in, std::size_t sz, std::size_t &pos, uint32_t &out) {
                if (pos + 4 > sz) {
                    return false;
                }
                out = static_cast<uint32_t>(in[pos]) | (static_cast<uint32_t>(in[pos + 1]) << 8) | (static_cast<uint32_t>(in[pos + 2]) << 16) |
                      (static_cast<uint32_t>(in[pos + 3]) << 24);
                pos += 4;
                return true;
            }

            inline bool ReadU64(const uint8_t *in, std::size_t sz, std::size_t &pos, uint64_t &out) {
                uint32_t lo = 0;
                uint32_t hi = 0;
                if (!ReadU32(in, sz, pos, lo) || !ReadU32(in, sz, pos, hi)) {
                    return false;
                }
                out = static_cast<uint64_t>(lo) | (static_cast<uint64_t>(hi) << 32);
                return true;
            }

            template <typename T> inline void WriteAny(std::vector<uint8_t> &out, const T &val) {
                if constexpr (std::is_same_v<T, QBX::DString>) {
                    out.push_back(2);
                    const uint64_t len = static_cast<uint64_t>(std::max<int64_t>(0, val.Length()));
                    AppendU64(out, len);
                    if (len > 0 && val.Data()) {
                        const auto *p = reinterpret_cast<const uint8_t *>(val.Data());
                        out.insert(out.end(), p, p + len);
                    }
                } else if constexpr (IsFString<T>::value) {
                    out.push_back(3);
                    const std::string_view sv = val.View();
                    AppendU64(out, static_cast<uint64_t>(sv.size()));
                    const auto *p = reinterpret_cast<const uint8_t *>(sv.data());
                    out.insert(out.end(), p, p + sv.size());
                } else if constexpr (IsDArray<T>::value) {
                    out.push_back(4);
                    const uint32_t ndims = static_cast<uint32_t>(val.Dimensions());
                    AppendU32(out, ndims);
                    for (uint32_t d = 0; d < ndims; ++d) {
                        AppendU64(out, static_cast<uint64_t>(val.LowerBound(d)));
                        AppendU64(out, static_cast<uint64_t>(val.Size(d)));
                    }
                    const uint64_t total = static_cast<uint64_t>(val.size());
                    AppendU64(out, total);
                    for (uint64_t i = 0; i < total; ++i) {
                        WriteAny(out, val[static_cast<std::size_t>(i)]);
                    }
                } else if constexpr (IsStdArray<T>::value) {
                    out.push_back(5);
                    AppendU64(out, static_cast<uint64_t>(val.size()));
                    for (std::size_t i = 0; i < val.size(); ++i) {
                        WriteAny(out, val[i]);
                    }
                } else if constexpr (std::is_same_v<T, QBX::type_mem_block>) {
                    out.push_back(0);
                } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T> || IsBitType<T>::value) {
                    out.push_back(1);
                    AppendU32(out, static_cast<uint32_t>(sizeof(T)));
                    const auto *p = reinterpret_cast<const uint8_t *>(&val);
                    out.insert(out.end(), p, p + sizeof(T));
                } else {
                    out.push_back(6);
                    QbcCommonWrite(out, val);
                }
            }

            template <typename T> inline bool ReadAny(const uint8_t *in, std::size_t sz, std::size_t &pos, T &val) {
                if (pos >= sz) {
                    return false;
                }
                const uint8_t tag = in[pos++];
                if constexpr (std::is_same_v<T, QBX::DString>) {
                    if (tag != 2) {
                        return false;
                    }
                    uint64_t len = 0;
                    if (!ReadU64(in, sz, pos, len) || pos + len > sz) {
                        return false;
                    }
                    val = QBX::DString(reinterpret_cast<const char *>(in + pos), static_cast<int64_t>(len));
                    pos += static_cast<std::size_t>(len);
                    return true;
                } else if constexpr (IsFString<T>::value) {
                    if (tag != 3) {
                        return false;
                    }
                    uint64_t len = 0;
                    if (!ReadU64(in, sz, pos, len) || pos + len > sz) {
                        return false;
                    }
                    val = std::string_view(reinterpret_cast<const char *>(in + pos), static_cast<std::size_t>(len));
                    pos += static_cast<std::size_t>(len);
                    return true;
                } else if constexpr (IsDArray<T>::value) {
                    if (tag != 4) {
                        return false;
                    }
                    uint32_t ndims = 0;
                    if (!ReadU32(in, sz, pos, ndims) || ndims > 64) {
                        return false;
                    }
                    std::vector<int64_t> lb(ndims);
                    std::vector<int64_t> dims(ndims);
                    for (uint32_t d = 0; d < ndims; ++d) {
                        uint64_t uLb = 0;
                        uint64_t uSz = 0;
                        if (!ReadU64(in, sz, pos, uLb) || !ReadU64(in, sz, pos, uSz)) {
                            return false;
                        }
                        lb[d] = static_cast<int64_t>(uLb);
                        dims[d] = static_cast<int64_t>(uSz);
                    }
                    uint64_t total = 0;
                    if (!ReadU64(in, sz, pos, total) || total > (sz - pos)) {
                        return false;
                    }
                    val.Resize(lb, dims);
                    const std::size_t count = std::min<std::size_t>(val.size(), static_cast<std::size_t>(total));
                    for (std::size_t i = 0; i < count; ++i) {
                        if (!ReadAny(in, sz, pos, val[i])) {
                            return false;
                        }
                    }
                    return true;
                } else if constexpr (IsStdArray<T>::value) {
                    if (tag != 5) {
                        return false;
                    }
                    uint64_t total = 0;
                    if (!ReadU64(in, sz, pos, total)) {
                        return false;
                    }
                    for (uint64_t i = 0; i < total; ++i) {
                        typename T::value_type elem{};
                        if (!ReadAny(in, sz, pos, elem)) {
                            return false;
                        }
                        if (i < val.size()) {
                            val[static_cast<std::size_t>(i)] = std::move(elem);
                        }
                    }
                    return true;
                } else if constexpr (std::is_same_v<T, QBX::type_mem_block>) {
                    return tag == 0;
                } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T> || IsBitType<T>::value) {
                    if (tag != 1) {
                        return false;
                    }
                    uint32_t bsz = 0;
                    if (!ReadU32(in, sz, pos, bsz) || bsz != sizeof(T) || pos + bsz > sz) {
                        return false;
                    }
                    std::memcpy(&val, in + pos, sizeof(T));
                    pos += sizeof(T);
                    return true;
                } else {
                    if (tag != 6) {
                        return false;
                    }
                    return QbcCommonRead(in, sz, pos, val);
                }
            }

            // Keep the nested fixed-array encoding for CHAIN, traversing each module's
            // logical dimensions over its column-major COMMON storage.
            template <typename T>
            inline void WriteFixedView(std::vector<uint8_t> &out, const QBX::ArrayView<T> &view, std::size_t dim, std::size_t base, std::size_t stride) {
                const auto size = static_cast<std::size_t>(view.Size(dim));
                const bool last = dim + 1 == view.Dimensions();
                const bool padding = last && dim == 0 && view.LowerBound(0) > 0;
                out.push_back(5);
                AppendU64(out, size + padding);
                if (padding) {
                    WriteAny(out, T{});
                }
                for (std::size_t i = 0; i < size; ++i) {
                    const std::size_t index = base + i * stride;
                    if (last) {
                        WriteAny(out, view[index]);
                    } else {
                        WriteFixedView(out, view, dim + 1, index, stride * size);
                    }
                }
            }

            template <typename T> inline void WriteAny(std::vector<uint8_t> &out, const QBX::ArrayView<T> &view) {
                WriteFixedView(out, view, 0, 0, 1);
            }

            template <typename T>
            inline bool ReadFixedView(const uint8_t *in, std::size_t sz, std::size_t &pos, QBX::ArrayView<T> &view, std::size_t dim, std::size_t base,
                                      std::size_t stride, bool inBounds) {
                uint64_t count = 0;
                if (pos >= sz || in[pos++] != 5 || !ReadU64(in, sz, pos, count)) {
                    return false;
                }
                const auto size = static_cast<std::size_t>(view.Size(dim));
                const bool last = dim + 1 == view.Dimensions();
                const bool padding = last && dim == 0 && view.LowerBound(0) > 0;
                for (uint64_t i = 0; i < count; ++i) {
                    const bool fits = inBounds && i >= padding && i - padding < size;
                    const std::size_t index = fits ? base + static_cast<std::size_t>(i - padding) * stride : 0;
                    if (last) {
                        T elem{};
                        if (!ReadAny(in, sz, pos, elem)) {
                            return false;
                        }
                        if (fits) {
                            view[index] = std::move(elem);
                        }
                    } else if (!ReadFixedView(in, sz, pos, view, dim + 1, index, stride * size, fits)) {
                        return false;
                    }
                }
                return true;
            }

            template <typename T> inline bool ReadAny(const uint8_t *in, std::size_t sz, std::size_t &pos, QBX::ArrayView<T> &view) {
                return ReadFixedView(in, sz, pos, view, 0, 0, 1, true);
            }

            inline void SerializeBlocks(std::vector<uint8_t> &out, const std::vector<std::pair<std::string, std::vector<std::vector<uint8_t>>>> &blocks) {
                out.clear();
                out.insert(out.end(), {'Q', 'B', 'X', 'C'});
                AppendU32(out, 1);
                AppendU32(out, static_cast<uint32_t>(blocks.size()));
                for (const auto &blk : blocks) {
                    AppendU32(out, static_cast<uint32_t>(blk.first.size()));
                    const auto *np = reinterpret_cast<const uint8_t *>(blk.first.data());
                    out.insert(out.end(), np, np + blk.first.size());
                    AppendU32(out, static_cast<uint32_t>(blk.second.size()));
                    for (const auto &entry : blk.second) {
                        AppendU32(out, static_cast<uint32_t>(entry.size()));
                        out.insert(out.end(), entry.begin(), entry.end());
                    }
                }
            }

            inline std::map<std::string, std::vector<std::vector<uint8_t>>> DeserializeBlocks(const uint8_t *in, std::size_t sz) {
                std::map<std::string, std::vector<std::vector<uint8_t>>> result;
                if (!in || sz < 12 || in[0] != 'Q' || in[1] != 'B' || in[2] != 'X' || in[3] != 'C') {
                    return result;
                }
                std::size_t pos = 4;
                uint32_t version = 0;
                uint32_t blockCount = 0;
                if (!ReadU32(in, sz, pos, version) || version != 1 || !ReadU32(in, sz, pos, blockCount)) {
                    return result;
                }
                for (uint32_t b = 0; b < blockCount; ++b) {
                    uint32_t nameLen = 0;
                    if (!ReadU32(in, sz, pos, nameLen) || pos + nameLen > sz) {
                        break;
                    }
                    std::string name(reinterpret_cast<const char *>(in + pos), nameLen);
                    pos += nameLen;
                    uint32_t entryCount = 0;
                    if (!ReadU32(in, sz, pos, entryCount)) {
                        break;
                    }
                    auto &entries = result[name];
                    for (uint32_t e = 0; e < entryCount; ++e) {
                        uint32_t entryLen = 0;
                        if (!ReadU32(in, sz, pos, entryLen) || pos + entryLen > sz) {
                            return result;
                        }
                        entries.emplace_back(in + pos, in + pos + entryLen);
                        pos += entryLen;
                    }
                }
                return result;
            }

            template <typename T> inline void ReadEntry(const std::vector<std::vector<uint8_t>> &entries, std::size_t index, T &val) {
                if (index >= entries.size() || entries[index].empty()) {
                    return;
                }
                std::size_t pos = 0;
                (void)ReadAny(entries[index].data(), entries[index].size(), pos, val);
            }
        } // namespace CommonIO

        extern int g_argc;
        extern char **g_argv;

    } // namespace System
} // namespace QBX

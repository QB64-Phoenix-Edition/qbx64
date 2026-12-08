// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_codec.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace QBX {

    namespace Codec {

        namespace {

            constexpr uint32_t Rotl(uint32_t x, uint32_t n) {
                return (x << n) | (x >> (32 - n));
            }

            constexpr uint32_t LoadBigEndian32(const uint8_t *data) {
                return (static_cast<uint32_t>(data[0]) << 24) | (static_cast<uint32_t>(data[1]) << 16) | (static_cast<uint32_t>(data[2]) << 8) |
                       static_cast<uint32_t>(data[3]);
            }

            void StoreBigEndian32(uint8_t *out, uint32_t value) {
                out[0] = static_cast<uint8_t>(value >> 24);
                out[1] = static_cast<uint8_t>(value >> 16);
                out[2] = static_cast<uint8_t>(value >> 8);
                out[3] = static_cast<uint8_t>(value);
            }

            void ProcessSha1Block(uint32_t state[5], const uint8_t block[64]) {
                std::array<uint32_t, 80> w{};

                for (std::size_t i = 0; i < 16; ++i) {
                    w[i] = LoadBigEndian32(block + i * 4);
                }

                for (std::size_t i = 16; i < 80; ++i) {
                    w[i] = Rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
                }

                uint32_t a = state[0];
                uint32_t b = state[1];
                uint32_t c = state[2];
                uint32_t d = state[3];
                uint32_t e = state[4];

                for (std::size_t i = 0; i < 20; ++i) {
                    const uint32_t f = (b & c) | ((~b) & d);
                    const uint32_t k = 0x5A827999u;
                    const uint32_t temp = Rotl(a, 5) + f + e + k + w[i];
                    e = d;
                    d = c;
                    c = Rotl(b, 30);
                    b = a;
                    a = temp;
                }

                for (std::size_t i = 20; i < 40; ++i) {
                    const uint32_t f = b ^ c ^ d;
                    const uint32_t k = 0x6ED9EBA1u;
                    const uint32_t temp = Rotl(a, 5) + f + e + k + w[i];
                    e = d;
                    d = c;
                    c = Rotl(b, 30);
                    b = a;
                    a = temp;
                }

                for (std::size_t i = 40; i < 60; ++i) {
                    const uint32_t f = (b & c) | (b & d) | (c & d);
                    const uint32_t k = 0x8F1BBCDCu;
                    const uint32_t temp = Rotl(a, 5) + f + e + k + w[i];
                    e = d;
                    d = c;
                    c = Rotl(b, 30);
                    b = a;
                    a = temp;
                }

                for (std::size_t i = 60; i < 80; ++i) {
                    const uint32_t f = b ^ c ^ d;
                    const uint32_t k = 0xCA62C1D6u;
                    const uint32_t temp = Rotl(a, 5) + f + e + k + w[i];
                    e = d;
                    d = c;
                    c = Rotl(b, 30);
                    b = a;
                    a = temp;
                }

                state[0] += a;
                state[1] += b;
                state[2] += c;
                state[3] += d;
                state[4] += e;
            }

            void ComputeSha1(std::string_view input, uint8_t digest[20]) {
                std::array<uint32_t, 5> state = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};

                std::array<uint8_t, 64> buffer{};
                std::size_t bufferLength = 0;
                uint64_t totalBits = 0;

                for (char ch : input) {
                    buffer[bufferLength++] = static_cast<uint8_t>(ch);
                    totalBits += 8;

                    if (bufferLength == 64) {
                        ProcessSha1Block(state.data(), buffer.data());
                        bufferLength = 0;
                    }
                }

                // Padding.
                buffer[bufferLength++] = 0x80;

                if (bufferLength > 56) {
                    while (bufferLength < 64) {
                        buffer[bufferLength++] = 0;
                    }
                    ProcessSha1Block(state.data(), buffer.data());
                    bufferLength = 0;
                }

                while (bufferLength < 56) {
                    buffer[bufferLength++] = 0;
                }

                // Append length as a 64-bit big-endian integer.
                for (int i = 7; i >= 0; --i) {
                    buffer[bufferLength++] = static_cast<uint8_t>((totalBits >> (i * 8)) & 0xFF);
                }

                ProcessSha1Block(state.data(), buffer.data());

                for (std::size_t i = 0; i < 5; ++i) {
                    StoreBigEndian32(digest + i * 4, state[i]);
                }
            }

        } // namespace

        DString Sha1(std::string_view input) {
            std::array<uint32_t, 5> words{};
            uint8_t digest[20];

            ComputeSha1(input, digest);

            for (std::size_t i = 0; i < 5; ++i) {
                words[i] = LoadBigEndian32(digest + i * 4);
            }

            return HashHex(words.data(), 5, false);
        }

    } // namespace Codec

} // namespace QBX

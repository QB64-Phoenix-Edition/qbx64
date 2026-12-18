// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_random.hpp"
#include "console/qbx_console.hpp"

#include <bit>
#include <cstdint>
#include <cstdlib>

namespace QBX {

    namespace Random {

        namespace {

            constexpr uint32_t InitialSeed = 0x50000u; // 327680
            constexpr uint32_t Modulus = 0x1000000u;   // 2 ^ 24
            constexpr uint32_t Multiplier = 16598013u;
            constexpr uint32_t Increment = 12820163u;

            inline uint32_t &Seed() {
                static uint32_t seed = InitialSeed;
                return seed;
            }

            inline void AdvanceSeed() {
                Seed() = (Seed() * Multiplier + Increment) & (Modulus - 1u);
            }

            inline float SeedToFloat() {
                return static_cast<float>(static_cast<double>(Seed()) / static_cast<double>(Modulus));
            }

            inline uint32_t HighWordFromDouble(double value) {
                const uint64_t bits = std::bit_cast<uint64_t>(value);
                uint32_t m = static_cast<uint32_t>(bits >> 32u); // high 32 bits of IEEE 754 representation
                m ^= (m >> 16u);
                return m;
            }

        } // unnamed namespace

        float Rnd(float n) {
            if (n != 0.0f) {
                if (n < 0.0f) {
                    const uint32_t m = std::bit_cast<uint32_t>(n);
                    Seed() = (m & 0xFFFFFFu) + ((m & 0xFF000000u) >> 24u);
                }
                AdvanceSeed();
            }
            return SeedToFloat();
        }

        void Randomize() {
            QBX::Console::Print("Random-number seed (-32768 to 32767)? ", false);
            const QBX::DString line = QBX::Console::ReadLine();

            int64_t value = 0;
            if (line.Length() > 0) {
                const char *data = line.Data();
                char *end = nullptr;
                const long parsed = std::strtol(data, &end, 10);
                if (end != data) {
                    value = static_cast<int64_t>(parsed);
                }
            }

            const uint32_t m = static_cast<uint32_t>(value) & 0xFFFFu;
            Seed() = (m << 8u) | (Seed() & 0xFFu);
        }

        void Randomize(double seed) {
            const uint32_t m = HighWordFromDouble(seed);
            Seed() = ((m & 0xFFFFu) << 8u) | (Seed() & 0xFFu);
        }

        void RandomizeUsing(double seed) {
            const uint32_t m = HighWordFromDouble(seed);
            Seed() = ((m & 0xFFFFu) << 8u) | (InitialSeed & 0xFFu);
        }

        void Reset() {
            Seed() = InitialSeed;
        }

    } // namespace Random

} // namespace QBX

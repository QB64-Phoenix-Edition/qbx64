// QBX64 - COMMON storage shared by linked BASIC modules
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace QBX::Common {

    inline constexpr uint32_t LayoutVersion = 1;

    template <std::size_t N> struct RecordLayout {
        char text[N];

        constexpr RecordLayout(const char (&signature)[N]) : text{} {
            for (std::size_t i = 0; i < N; ++i) {
                text[i] = signature[i];
            }
        }
    };

    // C++ record identity follows field layout. BASIC names are aliases emitted by the compiler.
    template <RecordLayout Layout> struct Record;

    struct SlotLayout {
        std::string_view block; // Empty for blank COMMON
        std::size_t position;
        std::string_view signature;
        std::string_view type;
        std::string_view variable;
        std::string_view file;
        int32_t line;
        int32_t column;
    };

    using SlotKey = std::pair<std::string_view, std::size_t>;

    class LayoutValidator {
      public:
        // Return the earlier declaration if the two slots cannot share storage.
        const SlotLayout *Add(const SlotLayout &slot) {
            const auto [it, inserted] = slots.try_emplace(SlotKey{slot.block, slot.position}, &slot);
            return !inserted && it->second->signature != slot.signature ? it->second : nullptr;
        }

      private:
        std::map<SlotKey, const SlotLayout *> slots;
    };

    inline std::string DescribeMismatch(const SlotLayout &slot, const SlotLayout &other) {
        std::string block = slot.block.empty() ? "Blank COMMON" : "COMMON /" + std::string(slot.block) + "/";
        return block + " slot " + std::to_string(slot.position + 1) + " for '" + std::string(slot.variable) + "' has incompatible type '" +
               std::string(slot.type) + "' (other declaration '" + std::string(other.variable) + "' has type '" + std::string(other.type) + "')";
    }

    struct LinkedSlot {
        SlotLayout layout;
        void *(*storage)();
        void (*bind)(void *);
        void (*reset)(void *);
    };

    struct Module {
        Module(uint32_t version, std::span<const LinkedSlot> slots);

        const uint32_t version;
        const std::span<const LinkedSlot> slots;
        Module *next = nullptr;
    };

    template <typename T, auto Id> void *MakeStorage() {
        static T value{};
        return &value;
    }

    template <typename T> void ResetStorage(void *storage) {
        *static_cast<T *>(storage) = T{};
    }

    bool BindModules();
    void Clear();

} // namespace QBX::Common

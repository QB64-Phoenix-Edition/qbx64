// QBX64 - COMMON storage shared by linked BASIC modules
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "../qbx_common.hpp"
#include <cstdio>
#include <vector>

namespace QBX::Common {

    namespace {

        Module *modules = nullptr;

        struct Storage {
            void *address;
            void (*reset)(void *);
        };

        std::vector<Storage> sharedStorage;

    } // namespace

    Module::Module(uint32_t version, std::span<const LinkedSlot> slots) : version(version), slots(slots), next(modules) {
        modules = this;
    }

    bool BindModules() {
        LayoutValidator validator;
        for (const Module *module = modules; module; module = module->next) {
            if (module->version != LayoutVersion) {
                std::fprintf(stderr, "Incompatible COMMON object layout version %u. Rebuild the BASIC modules\n", module->version);
                return false;
            }
            for (const LinkedSlot &slot : module->slots) {
                if (const SlotLayout *other = validator.Add(slot.layout)) {
                    const SlotLayout &layout = slot.layout;
                    std::fprintf(stderr, "%s:%d:%d: error: %s\n%s:%d:%d: note: Other COMMON declaration\n", std::string(layout.file).c_str(), layout.line,
                                 layout.column, DescribeMismatch(layout, *other).c_str(), std::string(other->file).c_str(), other->line, other->column);
                    return false;
                }
            }
        }

        std::map<SlotKey, void *> addresses;
        for (const Module *module = modules; module; module = module->next) {
            for (const LinkedSlot &slot : module->slots) {
                auto [it, inserted] = addresses.try_emplace(SlotKey{slot.layout.block, slot.layout.position}, nullptr);
                if (inserted) {
                    it->second = slot.storage();
                    sharedStorage.push_back({it->second, slot.reset});
                }
                slot.bind(it->second);
            }
        }
        return true;
    }

    void Clear() {
        for (const Storage &storage : sharedStorage) {
            storage.reset(storage.address);
        }
    }

} // namespace QBX::Common

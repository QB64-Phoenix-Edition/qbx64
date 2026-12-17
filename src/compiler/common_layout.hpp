// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "../runtime/common/qbx_common.hpp"
#include "symbol_table.hpp"
#include <algorithm>
#include <limits>

namespace QBC {

    inline std::optional<std::size_t> CommonArraySize(const TypeRef &type) {
        std::size_t count = 1;
        for (const auto &dim : type.dimensions) {
            if (dim.upper < dim.lower) {
                return std::nullopt;
            }
            const uint64_t difference = static_cast<uint64_t>(dim.upper) - static_cast<uint64_t>(dim.lower);
            if (difference >= static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) || difference >= std::numeric_limits<std::size_t>::max() / count) {
                return std::nullopt;
            }
            count *= static_cast<std::size_t>(difference + 1);
        }
        return count;
    }

    inline std::string DescribeStorageType(const TypeRef &type, const TypeSystem &types, std::vector<std::string_view> &records) {
        if (type.IsUserType()) {
            const UserTypeInfo *record = types.FindUserType(type.userTypeName);
            if (!record) {
                return "TYPE " + type.userTypeName;
            }
            const auto recursive = std::find(records.begin(), records.end(), record->name);
            if (recursive != records.end()) {
                return "TYPE @" + std::to_string(recursive - records.begin());
            }
            records.push_back(record->name);
            std::string signature = record->packing == TypePacking::Aligned ? "_ALIGNED TYPE(" : "_PACKED TYPE(";
            for (const auto &field : record->fields) {
                signature += DescribeStorageType(*field.type, types, records) + ";";
            }
            records.pop_back();
            return signature + ")";
        }
        if (type.IsArray()) {
            std::string signature = type.IsFixedArray() ? "_STATIC ARRAY(" : "_DYNAMIC ARRAY(";
            if (type.commonFixedArray) {
                signature += std::to_string(CommonArraySize(type).value_or(0));
            } else if (!records.empty() || type.IsFixedArray()) {
                for (const auto &dim : type.dimensions) {
                    signature += std::to_string(dim.lower) + " TO " + std::to_string(dim.upper) + ";";
                }
            }
            return signature + ") OF " + DescribeStorageType(*type.elementType, types, records);
        }
        if (type.IsEnum()) {
            return "ENUM " + type.userTypeName + " AS " + DescribeStorageType(*type.elementType, types, records);
        }
        if (type.kind == TypeRef::Kind::FixedString || type.kind == TypeRef::Kind::Bit || type.kind == TypeRef::Kind::UnsignedBit) {
            return type.TypeName() + " * " + std::to_string(type.fixedLength);
        }
        return type.TypeName();
    }

    inline std::string DescribeStorageType(const TypeRef &type, const TypeSystem &types) {
        std::vector<std::string_view> records;
        return DescribeStorageType(type, types, records);
    }

    inline std::vector<const Symbol *> CollectCommonSymbols(const SymbolTable &symbols) {
        std::vector<const Symbol *> result;
        for (const Symbol *symbol : symbols.RootScope()->AllSymbols()) {
            if (symbol->commonSlot) {
                result.push_back(symbol);
            }
        }
        std::sort(result.begin(), result.end(), [](const Symbol *a, const Symbol *b) { return a->commonSlot->localIndex < b->commonSlot->localIndex; });
        return result;
    }

    struct CommonDeclaration {
        CommonSlot slot;
        std::string name;
        std::string signature;
        std::string type;

        QBX::Common::SlotLayout Layout() const {
            return {slot.block, slot.position, signature, type, name, slot.location.file, slot.location.line, slot.location.col};
        }
    };

    inline CommonDeclaration DescribeCommon(const Symbol &symbol, const TypeSystem &types) {
        auto signature = DescribeStorageType(*symbol.type, types);
        std::string type = symbol.type->IsUserType() ? symbol.type->TypeName() + " " + signature : signature;
        return {*symbol.commonSlot, symbol.name, std::move(signature), std::move(type)};
    }

} // namespace QBC

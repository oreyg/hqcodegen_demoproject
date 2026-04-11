/*
 * Copyright (c) 2026 Hokku Project
 *
 * Simple archive that prints reflected field names and values to stdout.
 */

#pragma once

#include "Introspect/MetaArchive.h"

#include <iostream>

namespace hq::rtti
{

    class PrintArchive final : public IArchive
    {
    private:
        int depth = 0;

        void indent() const
        {
            for (int i = 0; i < depth; ++i)
                std::cout << "  ";
        }

    public:
        bool Obj(Accessor accessor, uintptr_t& stack, void* data) override
        {
            indent();
            auto name = accessor.Name();
            if (!name.empty())
                std::cout << name << ":\n";
            ++depth;
            return true;
        }

        void Pop(Accessor accessor, uintptr_t stack) override
        {
            --depth;
        }

        void Map(Accessor accessor, Property property) override
        {
            indent();
            std::cout << accessor.Name() << " = ";
            switch (property.Type())
            {
            case EType::B8:  std::cout << (property.Get<b8>() ? "true" : "false"); break;
            case EType::I8:  std::cout << (int)property.Get<i8>(); break;
            case EType::U8:  std::cout << (int)property.Get<u8>(); break;
            case EType::I32: std::cout << property.Get<i32>(); break;
            case EType::I64: std::cout << property.Get<i64>(); break;
            case EType::U32: std::cout << property.Get<u32>(); break;
            case EType::U64: std::cout << property.Get<u64>(); break;
            case EType::F32: std::cout << property.Get<f32>(); break;
            case EType::F64: std::cout << property.Get<f64>(); break;
            case EType::StrT: std::cout << "\"" << property.Get<std::string>() << "\""; break;
            default: std::cout << "?"; break;
            }
            std::cout << "\n";
        }
    };

} // namespace hq::rtti

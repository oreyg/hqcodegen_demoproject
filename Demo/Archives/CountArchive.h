/*
 * Copyright (c) 2026 Hokku Project
 *
 * Simple archive that counts reflected fields.
 */

#pragma once

#include "Introspect/MetaArchive.h"

namespace hq::rtti
{

    class CountArchive final : public IArchive
    {
    public:
        int count = 0;

        void Map(Accessor accessor, Property property) override
        {
            ++count;
        }
    };

} // namespace hq::rtti

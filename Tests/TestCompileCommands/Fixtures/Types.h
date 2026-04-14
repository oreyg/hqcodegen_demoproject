/*
 * Copyright (c) 2026 Hokku Project
 *
 * Base types included by Reflect.h — verifies that compile_commands mode
 * expands includes (single-file mode would not see these).
 */

#pragma once

namespace sample
{

    struct FBase
    {
        float x = 0.f;
        float y = 0.f;
    };

} // namespace sample

/*
 * Copyright (c) 2026 Hokku Project
 *
 * Fixture for TestCompileCommands — exercises all reflection patterns
 * while relying on cross-file includes (Types.h) that only work
 * with compile_commands full-parse mode.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"
#include "Types.h"

namespace sample
{

    // Freestanding HQREFLECT
    HQREFLECT(FBase, x, y);

    // HQMETA with inheritance from FBase (defined in Types.h)
    struct FDerived : FBase
    {
        float z = 0.f;

        HQMETA(z);
    };

    // HQMETA with multiple fields
    struct FColor
    {
        float r = 1.f;
        float g = 1.f;
        float b = 1.f;

        HQMETA(r, g, b);
    };

    // HQMETA + HQMETHODS
    struct FTransform
    {
        float px = 0.f;
        float py = 0.f;
        float scale = 1.f;

        void SetPosition(float nx, float ny) { px = nx; py = ny; }
        float GetScale() const { return scale; }

        HQMETA(px, py, scale);
        HQMETHODS(SetPosition, GetScale);
    };

    // HQCLASS + [[Reflect]]
    struct FCircle
    {
        HQCLASS

        [[Reflect]] float cx = 0.f;
        [[Reflect]] float cy = 0.f;
        [[Reflect]] float radius = 1.f;
        float _internal = 0.f;

        [[Reflect]] float GetRadius() const { return radius; }
        void _helper() {}
    };

    // HQENUM
    enum class EShape
    {
        Circle,
        Square,
        Triangle
    };

    HQENUM(EShape);

    // HQFUNCTION
    inline float Distance(FBase a, FBase b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    HQFUNCTION(Distance)

} // namespace sample

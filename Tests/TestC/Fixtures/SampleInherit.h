/*
 * Fixtures for testing HQCLASS inheritance.
 * Verifies that generated Reflect() calls parent's Reflect().
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

namespace sample
{
    // Base with HQMETA (in-class Reflect)
    struct FBase
    {
        float baseX = 0.f;
        float baseY = 0.f;

        HQMETA(baseX, baseY);
    };

    // Derived with HQCLASS — should see baseX, baseY from parent + own fields
    struct FDerived : FBase
    {
        HQCLASS

        [[Reflect]] float derivedZ = 0.f;
    };

    // Base with HQREFLECT (free-standing Reflect)
    struct FFreeBase
    {
        float freeA = 0.f;
    };

    HQREFLECT(FFreeBase, freeA);

    // Derived from free-standing — should see freeA from parent + own fields
    struct FFreeDerived : FFreeBase
    {
        HQCLASS

        [[Reflect]] float freeB = 0.f;
    };

    // Two-level: HQCLASS inheriting from HQCLASS
    struct FLevel1
    {
        HQCLASS

        [[Reflect]] float l1 = 0.f;
    };

    struct FLevel2 : FLevel1
    {
        HQCLASS

        [[Reflect]] float l2 = 0.f;
    };

} // namespace sample

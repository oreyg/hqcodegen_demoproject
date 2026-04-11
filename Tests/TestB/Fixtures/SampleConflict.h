/*
 * Fixture that intentionally mixes HQCLASS with HQMETA.
 * CodeGen should emit static_assert for this.
 */

#pragma once

#include "HQRTTI.h"

namespace sample
{
    struct FBadMix
    {
        HQCLASS

        [[Reflect]] float x = 0.f;

        // This HQMETA should conflict with HQCLASS
        HQMETA(x);
    };

    struct FBadMixMethods
    {
        HQCLASS

        [[Reflect]] float x = 0.f;
        [[Reflect]] void Foo() {}

        // This HQMETHODS should conflict with HQCLASS
        HQMETHODS(Foo);
    };

    struct FBadMixReflect
    {
        HQCLASS

        [[Reflect]] float x = 0.f;
    };

    // This HQREFLECT should conflict with HQCLASS
    HQREFLECT(FBadMixReflect, x);

    // Hand-written in-class Reflect template conflicts with HQCLASS
    struct FBadMixExplicitMeta
    {
        HQCLASS

        [[Reflect]] float x = 0.f;

        template<typename Archive>
        inline void Reflect(Archive& archive)
        {
            hq::rtti::ReflectField(archive, "x", x);
        }
    };

    // Hand-written free-standing Reflect template conflicts with HQCLASS
    struct FBadMixExplicitReflect
    {
        HQCLASS

        [[Reflect]] float x = 0.f;
    };

    template<typename Archive>
    inline void Reflect(Archive& archive, FBadMixExplicitReflect& value)
    {
        hq::rtti::ReflectField(archive, "x", value.x);
    }

    // Duplicate HQMETHODS should be detected as a conflict
    struct FBadDuplicateMethods
    {
        HQMETA(x);

        float x = 0.f;

        void Foo() {}
        void Bar() {}

        HQMETHODS(Foo);
        HQMETHODS(Bar);
    };

    // --- Valid HQCLASS usage (no conflicts) ---

    struct FGoodClass
    {
        HQCLASS

        [[Reflect]] float x = 0.f;
        [[Reflect]] float y = 0.f;
        float _hidden = 0.f;

        [[Reflect]] void SetX(float nx) { x = nx; }
        [[Reflect]] float GetY() const { return y; }
        void _internal() {}
    };

    // Free-standing function alongside HQCLASS — no conflict
    inline float Add(float a, float b) { return a + b; }
    inline float Mul(float a, float b) { return a * b; }

    HQFUNCTION(Add, Mul)

    // Free-standing functions with [[Reflect]]
    [[Reflect]] inline float Sub(float a, float b) { return a - b; }
    [[Reflect]] inline float Div(float a, float b) { return a / b; }

} // namespace sample

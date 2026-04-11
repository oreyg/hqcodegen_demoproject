/*
 * Fixtures for testing CodeGen templates with the Introspect library.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

namespace sample
{

    struct FPoint
    {
        float x = 0.f;
        float y = 0.f;

        HQMETA(x, y);
    };

    struct FColor
    {
        float r = 1.f;
        float g = 1.f;
        float b = 1.f;

        HQMETA(r, g, b);
    };

    struct FShape
    {
        HQCLASS

        [[Reflect]] float width  = 0.f;
        [[Reflect]] float height = 0.f;

        [[Reflect]] float GetArea() const { return width * height; }
    };

    struct FWidget
    {
        float scale = 1.f;

        void SetScale(float s) { scale = s; }
        float GetScale() const { return scale; }

        HQMETA(scale);
        HQMETHODS(SetScale, GetScale);
    };

    enum class EColor
    {
        Red,
        Green,
        Blue
    };

    HQENUM(EColor);

    inline float Add(float a, float b) { return a + b; }

    HQFUNCTION(Add)

} // namespace sample

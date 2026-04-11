/*
 * Demo reflected types for CodeGen demonstration.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

namespace demo
{

    // Freestanding HQREFLECT: generates Reflect(Archive&, FVector2D&) at namespace scope
    struct FVector2D
    {
        float x = 0.f;
        float y = 0.f;
    };

    HQREFLECT(FVector2D, x, y);

    // Class-member HQMETA: generates Reflect(Archive&) inside class body
    struct FColor
    {
        float r = 1.f;
        float g = 1.f;
        float b = 1.f;
        float a = 1.f;

        HQMETA(r, g, b, a);
    };

    // HQMETA + HQMETHODS: both field and method reflection
    struct FTransform
    {
        float x = 0.f;
        float y = 0.f;
        float rotation = 0.f;
        float scale    = 1.f;

        HQMETA(x, y, rotation, scale);

        void SetPosition(float nx, float ny) { x = nx; y = ny; }
        float GetScale() const { return scale; }

        HQMETHODS(SetPosition, GetScale);
    };

    // HQCLASS + [[Reflect]] attribute-based reflection
    struct FCircle
    {
        HQCLASS

        [[Reflect]] float cx = 0.f;
        [[Reflect]] float cy = 0.f;
        [[Reflect]] float radius = 1.f;
        float _internal = 0.f; // not reflected

        [[Reflect]] float GetArea() const { return 3.14159f * radius * radius; }
        void _helper() {} // not reflected
    };

    // Free function reflection
    inline float Distance(FVector2D a, FVector2D b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    HQFUNCTION(Distance)

} // namespace demo

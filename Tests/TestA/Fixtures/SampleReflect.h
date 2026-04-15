/*
 * Sample header with HQREFLECT for testing CodeGen output.
 */

#pragma once

#include "HQRTTI.h"

namespace sample
{
    // Tests: freestanding HQREFLECT macro
    //  - class detection via Reflect() template at namespace scope
    //  - field listing via macro expansion
    struct FPoint2D
    {
        float x = 0.f;
        float y = 0.f;
    };

    HQREFLECT(FPoint2D, x, y);

    // Tests: HQMETA macro (class-member Reflect template)
    //  - class detection via Reflect() template inside class body
    //  - friend declaration generation
    struct FColor
    {
        float r = 1.f;
        float g = 1.f;
        float b = 1.f;
        float a = 1.f;

        HQMETA(r, g, b, a);
    };

    // Tests: hand-written Reflect method (same pattern as HQMETA but without the macro)
    //  - verifies codegen detects raw template<typename Archive> void Reflect() in class body
    struct FRect
    {
        float x = 0.f;
        float y = 0.f;
        float width  = 0.f;
        float height = 0.f;

        template<typename Archive>
        inline void Reflect(Archive& archive)
        {
            hq::rtti::ReflectField(archive, "x", x);
            hq::rtti::ReflectField(archive, "y", y);
            hq::rtti::ReflectField(archive, "width", width);
            hq::rtti::ReflectField(archive, "height", height);
        }
    };

    // Tests: hand-written freestanding Reflect template (same pattern as HQREFLECT but without the macro)
    //  - verifies codegen detects raw template<typename Archive> void Reflect(Archive&, T&) at namespace scope
    struct FSize
    {
        float w = 0.f;
        float h = 0.f;
    };

    template<typename Archive>
    inline void Reflect(Archive& archive, FSize& value)
    {
        hq::rtti::ReflectField(archive, "w", value.w);
        hq::rtti::ReflectField(archive, "h", value.h);
    }

    // Tests: HQMETA + HQMETHODS combined
    //  - class with both field reflection and method reflection
    //  - method binding generation (is_method=true, param counts, const vs non-const)
    struct FTransform2D
    {
        float x = 0.f;
        float y = 0.f;
        float rotation = 0.f;
        float scale    = 1.f;

        HQMETA(x, y, rotation, scale);

        void SetPosition(float nx, float ny) { x = nx; y = ny; }
        float GetRotation() const { return rotation; }

        HQMETHODS(SetPosition, GetRotation);
    };

    // Tests: commented-out HQMETHODS should be skipped, real one detected
    //  - commented-out has 1 method (Move), real one has 2 (Move, GetX)
    struct FMovable
    {
        float px = 0.f;
        float py = 0.f;

        HQMETA(px, py);

        void Move(float dx, float dy) { px += dx; py += dy; }
        float GetX() const { return px; }

        //HQMETHODS(Move)

        HQMETHODS(Move, GetX);
    };

    // Tests: HQCLASS + [[Reflect]] attribute-based reflection
    //  - class detection via HQCLASS marker
    //  - field detection via [[Reflect]] attribute scanning
    //  - method detection via [[Reflect]] attribute scanning
    struct FCircle
    {
        HQCLASS

        [[Reflect]] float cx = 0.f;
        [[Reflect]] float cy = 0.f;
        [[Reflect]] float radius = 1.f;
        float _internal = 0.f; // not reflected

        [[Reflect]] float GetRadius() const { return radius; }
        void _privateHelper() {} // not reflected
    };

    // Tests: HQCLASS with comments inside attribute brackets
    struct FAnnotated
    {
        HQCLASS

        [[ Reflect /* reflected */ ]] float value = 0.f;
        float _hidden = 0.f;
    };

    // Tests: HQFUNCTION (freestanding function reflection)
    //  - free function binding generation (is_method=false, param counts)
    inline float Distance(FPoint2D a, FPoint2D b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    inline FPoint2D Midpoint(FPoint2D a, FPoint2D b)
    {
        return { (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f };
    }

    HQFUNCTION(Distance, Midpoint)

    // Tests: HQCLASS + [[Reflect]] with custom attributes
    //  - custom attribute parsing: name-only, with args, multiple attrs
    struct FSlider
    {
        HQCLASS

        [[Reflect, Range(0.0f, 1.0f)]] float opacity = 1.0f;
        [[Reflect, DisplayName("Movement Speed"), Range(0.0f, 100.0f)]] float speed = 10.0f;
        [[Reflect]] float plain = 0.0f;
    };

} // namespace sample

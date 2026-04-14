/*
 * Copyright (c) 2026 Hokku Project
 *
 * Tests that compile_commands mode (full parsing with include expansion)
 * detects all reflection patterns. Mirrors TestA coverage but relies on
 * cross-file #include (Types.h) that only works in full-parse mode.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQSample.h"
#include "Reflect.h"

#include "Introspect/MetaRegistry.h"
#include "Introspect/MetaReflect.h"

#include <algorithm>
#include <cstring>

static hq::rtti::MetaRegistry& GetRegistry()
{
    static hq::rtti::MetaRegistry registry = []()
    {
        hq::rtti::MetaRegistry r;
        HQExportSymbols(&r);
        r.Resolve();
        return r;
    }();
    return registry;
}


TEST_CASE("reflected classes are detected")
{
    auto& registry = GetRegistry();
    auto classes = registry.GetClasses();
    REQUIRE(classes.size() >= 5);

    auto find = [&](std::string_view name) -> const hq::rtti::MetaClass*
    {
        for (const auto* cls : classes)
            if (cls->Typename().find(name) != std::string_view::npos)
                return cls;
        return nullptr;
    };

    SUBCASE("FBase is reflected (freestanding HQREFLECT)")
    {
        CHECK(find("FBase") != nullptr);
    }

    SUBCASE("FDerived is reflected (HQMETA + cross-file inheritance)")
    {
        auto* cls = find("FDerived");
        REQUIRE(cls != nullptr);
        CHECK(cls->GetNumFields() == 1);
    }

    SUBCASE("FColor is reflected (HQMETA)")
    {
        auto* cls = find("FColor");
        REQUIRE(cls != nullptr);
        CHECK(cls->GetNumFields() == 3);
    }

    SUBCASE("FTransform is reflected (HQMETA + HQMETHODS)")
    {
        auto* cls = find("FTransform");
        REQUIRE(cls != nullptr);
        CHECK(cls->GetNumFields() == 3);
        CHECK(cls->GetNumMethods() == 2);

        const auto* setPos = cls->GetMethod("SetPosition");
        REQUIRE(setPos != nullptr);
        CHECK_FALSE(setPos->IsConst());

        const auto* getScale = cls->GetMethod("GetScale");
        REQUIRE(getScale != nullptr);
        CHECK(getScale->IsConst());
    }

    SUBCASE("FCircle is reflected (HQCLASS + [[Reflect]])")
    {
        auto* cls = find("FCircle");
        REQUIRE(cls != nullptr);
        CHECK(cls->GetNumFields() == 3);
    }
}

TEST_CASE("reflected enums are detected")
{
    auto& registry = GetRegistry();
    const auto* meta = registry.GetEnum("sample::EShape");
    REQUIRE(meta != nullptr);

    auto& vals = meta->GetValues();
    REQUIRE(vals.size() == 3);
    CHECK(vals[0].name == "Circle");
    CHECK(vals[1].name == "Square");
    CHECK(vals[2].name == "Triangle");
}

TEST_CASE("enum to string conversion")
{
    CHECK(std::strcmp(sample::ReflectEnum(sample::EShape::Circle), "Circle") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EShape::Square), "Square") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EShape::Triangle), "Triangle") == 0);
}

TEST_CASE("HQCLASS [[Reflect]] fields are detected")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FCircle>());
    REQUIRE(cls != nullptr);

    auto& fields = cls->GetFields();
    REQUIRE(fields.size() == 3);
    CHECK(fields[0].GetFieldName() == "cx");
    CHECK(fields[1].GetFieldName() == "cy");
    CHECK(fields[2].GetFieldName() == "radius");
}

TEST_CASE("MetaClass creates instances through registry")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FColor>());
    REQUIRE(cls != nullptr);

    auto instance = cls->CreateInstance();
    REQUIRE(instance != nullptr);

    auto* color = static_cast<sample::FColor*>(instance.get());
    CHECK(color->r == 1.f);
    CHECK(color->g == 1.f);
    CHECK(color->b == 1.f);
}

TEST_CASE("ExportSymbols and ForceLink are callable")
{
    HQForceLink();
    CHECK(true);
}

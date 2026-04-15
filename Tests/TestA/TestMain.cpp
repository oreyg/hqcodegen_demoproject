/*
 * Copyright (c) 2026 Hokku Project
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQSample.h"
#include "SampleEnum.h"

#include <algorithm>
#include <cstring>

TEST_CASE("reflected classes are detected")
{
    auto classes = GetReflectedClasses_Sample();
    REQUIRE(classes.size() == 9);

    auto find = [&](const std::string& name) -> const ClassInfo*
    {
        auto it = std::find_if(classes.begin(), classes.end(),
            [&](const ClassInfo& c) {
                return c.name == name;
            });
        return it != classes.end() ? &(*it) : nullptr;
    };

    SUBCASE("FPoint2D is reflected (freestanding HQREFLECT)")
    {
        auto* info = find("sample::FPoint2D");
        REQUIRE(info != nullptr);
        CHECK(info->parents.empty());
    }

    SUBCASE("FColor is reflected (class HQMETA)")
    {
        auto* info = find("sample::FColor");
        REQUIRE(info != nullptr);
        CHECK(info->parents.empty());
    }

    SUBCASE("FRect is reflected (inline Reflect method)")
    {
        auto* info = find("sample::FRect");
        REQUIRE(info != nullptr);
        CHECK(info->parents.empty());
    }

    SUBCASE("FSize is reflected (freestanding Reflect template)")
    {
        auto* info = find("sample::FSize");
        REQUIRE(info != nullptr);
        CHECK(info->parents.empty());
    }

    SUBCASE("FCircle is reflected (HQCLASS + [[=Reflect]])")
    {
        auto* info = find("sample::FCircle");
        REQUIRE(info != nullptr);
        CHECK(info->parents.empty());
    }

    SUBCASE("FAnnotated with comments inside attribute brackets is reflected")
    {
        auto* info = find("sample::FAnnotated");
        REQUIRE(info != nullptr);
    }
}

TEST_CASE("HQCLASS field detection with comment in attribute")
{
    auto fields = GetReflectedFields_Sample();

    auto hasField = [&](const std::string& cls, const std::string& field) -> bool
    {
        auto it = std::find_if(fields.begin(), fields.end(),
            [&](const FieldInfo& f) {
                return f.class_name == cls && f.field_name == field;
            });
        return it != fields.end();
    };

    CHECK(hasField("sample::FAnnotated", "value"));
    CHECK_FALSE(hasField("sample::FAnnotated", "_hidden"));
}

TEST_CASE("reflected enums are detected")
{
    auto enums = GetReflectedEnums_Sample();
    REQUIRE(enums.size() == 1);

    auto& dir = enums[0];
    CHECK(dir.name == "sample::EDirection");
    REQUIRE(dir.values.size() == 4);
    CHECK(dir.values[0] == "North");
    CHECK(dir.values[1] == "South");
    CHECK(dir.values[2] == "East");
    CHECK(dir.values[3] == "West");
}

TEST_CASE("enum to string conversion")
{
    CHECK(std::strcmp(sample::ReflectEnum(sample::EDirection::North), "North") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EDirection::South), "South") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EDirection::East),  "East")  == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EDirection::West),  "West")  == 0);
}

TEST_CASE("reflected function bindings are detected")
{
    auto bindings = GetReflectedBindings_Sample();

    auto find = [&](const std::string& name) -> const FunctionBindingInfo*
    {
        auto it = std::find_if(bindings.begin(), bindings.end(),
            [&](const FunctionBindingInfo& b) {
                return b.name == name;
            });
        return it != bindings.end() ? &(*it) : nullptr;
    };

    SUBCASE("free functions are detected with correct params")
    {
        auto* dist = find("::sample::Distance");
        REQUIRE(dist != nullptr);
        CHECK_FALSE(dist->is_method);
        REQUIRE(dist->params.size() == 2);
        CHECK(dist->params[0].name == "a");
        CHECK(dist->params[0].index == 0);
        CHECK(dist->params[1].name == "b");
        CHECK(dist->params[1].index == 1);

        auto* mid = find("::sample::Midpoint");
        REQUIRE(mid != nullptr);
        CHECK_FALSE(mid->is_method);
        REQUIRE(mid->params.size() == 2);
        CHECK(mid->params[0].name == "a");
        CHECK(mid->params[1].name == "b");
    }

    SUBCASE("class methods are detected with correct params")
    {
        auto* setPos = find("SetPosition");
        REQUIRE(setPos != nullptr);
        CHECK(setPos->is_method);
        REQUIRE(setPos->params.size() == 2);
        CHECK(setPos->params[0].name == "nx");
        CHECK(setPos->params[0].index == 0);
        CHECK(setPos->params[1].name == "ny");
        CHECK(setPos->params[1].index == 1);

        auto* getRot = find("GetRotation");
        REQUIRE(getRot != nullptr);
        CHECK(getRot->is_method);
        CHECK(getRot->params.empty());
    }

    SUBCASE("HQCLASS [[Reflect]] methods are detected")
    {
        auto* getRadius = find("GetRadius");
        REQUIRE(getRadius != nullptr);
        CHECK(getRadius->is_method);
        CHECK(getRadius->params.empty());
    }

    SUBCASE("commented-out HQMETHODS is skipped, real one detected")
    {
        auto* move = find("Move");
        REQUIRE(move != nullptr);
        CHECK(move->is_method);
        REQUIRE(move->params.size() == 2);
        CHECK(move->params[0].name == "dx");
        CHECK(move->params[1].name == "dy");

        auto* getX = find("GetX");
        REQUIRE(getX != nullptr);
        CHECK(getX->is_method);
        CHECK(getX->params.empty());
    }
}

TEST_CASE("no conflicts in valid reflection")
{
    auto conflicts = GetReflectedConflicts_Sample();
    CHECK(conflicts.empty());
}

TEST_CASE("custom attributes on [[Reflect]] fields")
{
    auto attrs = GetReflectedAttributes_Sample();

    auto find = [&](const std::string& className, const std::string& fieldName, const std::string& attrName) -> const AttributeInfo*
    {
        auto it = std::find_if(attrs.begin(), attrs.end(),
            [&](const AttributeInfo& a) {
                return a.class_name == className && a.field_name == fieldName && a.attr_name == attrName;
            });
        return it != attrs.end() ? &(*it) : nullptr;
    };

    SUBCASE("Range attribute on opacity")
    {
        auto* attr = find("sample::FSlider", "opacity", "Range");
        REQUIRE(attr != nullptr);
        CHECK(attr->attr_args == "0.0f, 1.0f");
    }

    SUBCASE("DisplayName attribute on speed")
    {
        auto* attr = find("sample::FSlider", "speed", "DisplayName");
        REQUIRE(attr != nullptr);
        CHECK(attr->attr_args == "\"Movement Speed\"");
    }

    SUBCASE("Range attribute on speed")
    {
        auto* attr = find("sample::FSlider", "speed", "Range");
        REQUIRE(attr != nullptr);
        CHECK(attr->attr_args == "0.0f, 100.0f");
    }

    SUBCASE("plain field has no custom attributes")
    {
        auto* attr = find("sample::FSlider", "plain", "Range");
        CHECK(attr == nullptr);
    }
}

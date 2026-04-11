/*
 * Copyright (c) 2026 Hokku Project
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQConflict.h"

#include <algorithm>

TEST_CASE("HQCLASS cannot be mixed with HQMETA or HQMETHODS")
{
    auto conflicts = GetReflectedConflicts_Conflict();

    auto find = [&](const std::string& name) -> const ConflictInfo*
    {
        auto it = std::find_if(conflicts.begin(), conflicts.end(),
            [&](const ConflictInfo& c) {
                return c.fullname == name;
            });
        return it != conflicts.end() ? &(*it) : nullptr;
    };

    SUBCASE("mixing HQCLASS with HQMETA emits a conflict")
    {
        auto* info = find("sample::FBadMix");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("HQMETA") != std::string::npos);
    }

    SUBCASE("mixing HQCLASS with HQMETHODS emits a conflict")
    {
        auto* info = find("sample::FBadMixMethods");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("HQMETHODS") != std::string::npos);
    }

    SUBCASE("mixing HQCLASS with HQREFLECT emits a conflict")
    {
        auto* info = find("sample::FBadMixReflect");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("HQMETA") != std::string::npos);
    }

    SUBCASE("mixing HQCLASS with explicit in-class Reflect template emits a conflict")
    {
        auto* info = find("sample::FBadMixExplicitMeta");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("HQMETA") != std::string::npos);
    }

    SUBCASE("mixing HQCLASS with explicit free-standing Reflect template emits a conflict")
    {
        auto* info = find("sample::FBadMixExplicitReflect");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("HQMETA") != std::string::npos);
    }

    SUBCASE("duplicate HQMETHODS emits a conflict")
    {
        auto* info = find("sample::FBadDuplicateMethods");
        REQUIRE(info != nullptr);
        CHECK(info->message.find("multiple HQMETHODS") != std::string::npos);
    }

    SUBCASE("valid HQCLASS does not emit a conflict")
    {
        auto* info = find("sample::FGoodClass");
        CHECK(info == nullptr);
    }
}

TEST_CASE("HQCLASS detects [[Reflect]] fields")
{
    auto fields = GetReflectedFields_Conflict();

    auto findField = [&](const std::string& cls, const std::string& field) -> bool
    {
        auto it = std::find_if(fields.begin(), fields.end(),
            [&](const FieldInfo& f) {
                return f.class_name == cls && f.field_name == field;
            });
        return it != fields.end();
    };

    CHECK(findField("sample::FGoodClass", "x"));
    CHECK(findField("sample::FGoodClass", "y"));
    CHECK_FALSE(findField("sample::FGoodClass", "_hidden"));
}

TEST_CASE("HQCLASS detects [[Reflect]] methods")
{
    auto bindings = GetReflectedBindings_Conflict();

    auto find = [&](const std::string& name) -> const FunctionBindingInfo*
    {
        auto it = std::find_if(bindings.begin(), bindings.end(),
            [&](const FunctionBindingInfo& b) {
                return b.name == name;
            });
        return it != bindings.end() ? &(*it) : nullptr;
    };

    SUBCASE("SetX is detected with correct params")
    {
        auto* info = find("SetX");
        REQUIRE(info != nullptr);
        CHECK(info->is_method);
        REQUIRE(info->params.size() == 1);
        CHECK(info->params[0].name == "nx");
    }

    SUBCASE("GetY is detected with no params")
    {
        auto* info = find("GetY");
        REQUIRE(info != nullptr);
        CHECK(info->is_method);
        CHECK(info->params.empty());
    }

    SUBCASE("_internal is not reflected")
    {
        auto* info = find("_internal");
        CHECK(info == nullptr);
    }
}

TEST_CASE("free-standing functions coexist with HQCLASS")
{
    auto bindings = GetReflectedBindings_Conflict();

    auto find = [&](const std::string& name) -> const FunctionBindingInfo*
    {
        auto it = std::find_if(bindings.begin(), bindings.end(),
            [&](const FunctionBindingInfo& b) {
                return b.name == name;
            });
        return it != bindings.end() ? &(*it) : nullptr;
    };

    SUBCASE("Add is detected as a free function")
    {
        auto* info = find("::sample::Add");
        REQUIRE(info != nullptr);
        CHECK_FALSE(info->is_method);
        REQUIRE(info->params.size() == 2);
        CHECK(info->params[0].name == "a");
        CHECK(info->params[1].name == "b");
    }

    SUBCASE("Mul is detected as a free function")
    {
        auto* info = find("::sample::Mul");
        REQUIRE(info != nullptr);
        CHECK_FALSE(info->is_method);
        REQUIRE(info->params.size() == 2);
    }

    SUBCASE("[[Reflect]] free function Sub is detected")
    {
        auto* info = find("sample::Sub");
        REQUIRE(info != nullptr);
        CHECK_FALSE(info->is_method);
        REQUIRE(info->params.size() == 2);
        CHECK(info->params[0].name == "a");
        CHECK(info->params[1].name == "b");
    }

    SUBCASE("[[Reflect]] free function Div is detected")
    {
        auto* info = find("sample::Div");
        REQUIRE(info != nullptr);
        CHECK_FALSE(info->is_method);
        REQUIRE(info->params.size() == 2);
    }
}

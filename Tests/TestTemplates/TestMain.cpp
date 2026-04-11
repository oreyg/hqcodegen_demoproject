/*
 * Copyright (c) 2026 Hokku Project
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQSample.h"
#include "Fixtures.h"

#include "Introspect/MetaRegistry.h"
#include "Introspect/MetaReflect.h"
#include "Introspect/MetaArchive.h"

#include <cstring>

// ---- Registry populated by generated code ----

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


// ---- Test archive ----

namespace
{
    struct ValueCollector final : hq::rtti::IArchive
    {
        struct Entry { std::string name; hq::rtti::EType type; };
        std::vector<Entry> entries;

        bool Obj(hq::rtti::Accessor accessor, uintptr_t& stack, void* data) override
        {
            return true;
        }
        void Pop(hq::rtti::Accessor accessor, uintptr_t stack) override {}
        void Map(hq::rtti::Accessor accessor, hq::rtti::Property property) override
        {
            entries.push_back({ std::string(accessor.Name()), property.Type() });
        }
    };
}


// ---- Classes ----

TEST_CASE("generated code registers all reflected classes")
{
    auto& registry = GetRegistry();
    auto classes = registry.GetClasses();

    CHECK(classes.size() >= 4);

    CHECK(registry.GetClass(hq::rtti::Typename<sample::FPoint>()) != nullptr);
    CHECK(registry.GetClass(hq::rtti::Typename<sample::FColor>()) != nullptr);
    CHECK(registry.GetClass(hq::rtti::Typename<sample::FShape>()) != nullptr);
    CHECK(registry.GetClass(hq::rtti::Typename<sample::FWidget>()) != nullptr);
}

TEST_CASE("HQMETA class has correct fields")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FPoint>());
    REQUIRE(cls != nullptr);

    auto& fields = cls->GetFields();
    REQUIRE(fields.size() == 2);
    CHECK(fields[0].GetFieldName() == "x");
    CHECK(fields[1].GetFieldName() == "y");
}

TEST_CASE("HQCLASS has correct [[Reflect]] fields")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FShape>());
    REQUIRE(cls != nullptr);

    auto& fields = cls->GetFields();
    REQUIRE(fields.size() == 2);
    CHECK(fields[0].GetFieldName() == "width");
    CHECK(fields[1].GetFieldName() == "height");
}

TEST_CASE("HQMETHODS class has correct methods")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FWidget>());
    REQUIRE(cls != nullptr);

    CHECK(cls->GetNumMethods() == 2);

    const auto* setScale = cls->GetMethod("SetScale");
    REQUIRE(setScale != nullptr);
    CHECK_FALSE(setScale->IsConst());

    const auto* getScale = cls->GetMethod("GetScale");
    REQUIRE(getScale != nullptr);
    CHECK(getScale->IsConst());
}

TEST_CASE("HQCLASS Reflect() works through MetaClass vtable")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FShape>());
    REQUIRE(cls != nullptr);

    sample::FShape shape;
    shape.width = 5.f;
    shape.height = 3.f;

    ValueCollector collector;
    cls->Serialize(&collector, &shape);

    REQUIRE(collector.entries.size() == 2);
    CHECK(collector.entries[0].name == "width");
    CHECK(collector.entries[1].name == "height");
}


// ---- Enums ----

TEST_CASE("generated code registers enums")
{
    auto& registry = GetRegistry();
    // HQ_DMETAENUM uses #type which stringifies to "sample::EColor",
    // while Typename<> on MSVC produces "enum sample::EColor".
    // The generated code uses HQ_DMETAENUM, so look up by stringified name.
    const auto* meta = registry.GetEnum("sample::EColor");
    REQUIRE(meta != nullptr);

    auto& vals = meta->GetValues();
    REQUIRE(vals.size() == 3);
    CHECK(vals[0].name == "Red");
    CHECK(vals[1].name == "Green");
    CHECK(vals[2].name == "Blue");
}

TEST_CASE("generated ReflectEnum converts enum to string")
{
    CHECK(std::strcmp(sample::ReflectEnum(sample::EColor::Red), "Red") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EColor::Green), "Green") == 0);
    CHECK(std::strcmp(sample::ReflectEnum(sample::EColor::Blue), "Blue") == 0);
}


// ---- Serialize through registry ----

TEST_CASE("Serialize visits HQMETA fields with correct types")
{
    sample::FPoint pt{ 3.f, 4.f };
    ValueCollector collector;

    hq::rtti::Serialize(collector, pt);

    REQUIRE(collector.entries.size() == 2);
    CHECK(collector.entries[0].name == "x");
    CHECK(collector.entries[0].type == hq::rtti::EType::F32);
    CHECK(collector.entries[1].name == "y");
    CHECK(collector.entries[1].type == hq::rtti::EType::F32);
}

TEST_CASE("MetaClass::Serialize works through generated vtable")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FColor>());
    REQUIRE(cls != nullptr);

    sample::FColor color{ 0.2f, 0.4f, 0.6f };
    ValueCollector collector;

    cls->Serialize(&collector, &color);

    REQUIRE(collector.entries.size() == 3);
    CHECK(collector.entries[0].name == "r");
    CHECK(collector.entries[1].name == "g");
    CHECK(collector.entries[2].name == "b");
}


// ---- Instance creation through registry ----

TEST_CASE("MetaClass creates default instance with correct values")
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

TEST_CASE("MetaClass copy-constructs instance with correct values")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FPoint>());
    REQUIRE(cls != nullptr);

    sample::FPoint original{ 7.f, 8.f };
    auto copy = cls->CopyCTInstance(&original);
    REQUIRE(copy != nullptr);

    auto* pt = static_cast<sample::FPoint*>(copy.get());
    CHECK(pt->x == 7.f);
    CHECK(pt->y == 8.f);
}


// ---- Field type resolution ----

TEST_CASE("field types resolve to correct MetaType after Resolve()")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FPoint>());
    REQUIRE(cls != nullptr);

    auto& fields = cls->GetFields();
    for (const auto& field : fields)
    {
        const auto* fieldType = field.GetMetaType();
        REQUIRE(fieldType != nullptr);
        CHECK(fieldType->GetMetaType() == hq::rtti::EType::F32);
    }
}


// ---- ForceLink compiles ----

TEST_CASE("ForceLink function is callable")
{
    HQForceLink();
}

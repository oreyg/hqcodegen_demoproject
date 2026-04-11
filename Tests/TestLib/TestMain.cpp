/*
 * Copyright (c) 2026 Hokku Project
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQTypes.h"
#include "HQHash.h"
#include "HQTypename.h"
#include "HQMethodTraits.h"
#include "HQRTTI.h"

#include "Introspect/MetaCommon.h"
#include "Introspect/MetaType.h"
#include "Introspect/MetaField.h"
#include "Introspect/MetaMethod.h"
#include "Introspect/MetaEnum.h"
#include "Introspect/MetaClass.h"
#include "Introspect/MetaRegistry.h"
#include "Introspect/MetaArchive.h"
#include "Introspect/MetaReflect.h"
#include "Introspect/MetaAccessor.h"
#include "Introspect/MetaProperty.h"
#include "Introspect/MetaCallable.h"

#include <string>
#include <cstring>

// ---- Test types ----

namespace test
{
    struct FVec2
    {
        float x = 0.f;
        float y = 0.f;

        HQMETA(x, y);
    };

    struct FVec3 : FVec2
    {
        float z = 0.f;

        HQMETA(z);
    };

    HQREFLECT(FVec2, x, y);

    enum class EFruit
    {
        Apple,
        Banana,
        Cherry
    };

    HQENUM(EFruit);

    const hq::c8* ReflectEnum(EFruit value)
    {
        switch (value)
        {
        case EFruit::Apple:  return "Apple";
        case EFruit::Banana: return "Banana";
        case EFruit::Cherry: return "Cherry";
        }
        return "";
    }

    struct FWidget
    {
        int id = 0;
        float scale = 1.f;

        void SetId(int newId) { id = newId; }
        int GetId() const { return id; }

        HQMETA(id, scale);
        HQMETHODS(SetId, GetId);
    };

} // namespace test


// ---- Typename ----

TEST_CASE("Typename returns expected names")
{
    auto name = hq::rtti::Typename<float>();
    CHECK(name == "float");

    auto intName = hq::rtti::Typename<int>();
    CHECK(intName == "int");

    auto vecName = hq::rtti::Typename<test::FVec2>();
    CHECK(vecName.find("FVec2") != std::string_view::npos);
}


// ---- Hash ----

TEST_CASE("FNVa64 hash is deterministic")
{
    const char* str = "hello";
    auto h1 = hq::HashFNVa64(str, 5);
    auto h2 = hq::HashFNVa64(str, 5);
    CHECK(h1 == h2);
    CHECK(h1 != 0);
}

TEST_CASE("FNVa64 different strings produce different hashes")
{
    auto h1 = hq::HashFNVa64("apple", 5);
    auto h2 = hq::HashFNVa64("grape", 5);
    CHECK(h1 != h2);
}


// ---- HQMethodInfo ----

TEST_CASE("HQMethodInfo deduces method traits")
{
    using Info = hq::rtti::HQMethodInfo<decltype(&test::FWidget::SetId)>;
    CHECK(Info::NumArgs == 1);
    CHECK_FALSE(Info::IsConst);
    CHECK(Info::ReturnsVoid);

    using InfoConst = hq::rtti::HQMethodInfo<decltype(&test::FWidget::GetId)>;
    CHECK(InfoConst::NumArgs == 0);
    CHECK(InfoConst::IsConst);
    CHECK_FALSE(InfoConst::ReturnsVoid);
}


// ---- MetaRegistry ----

TEST_CASE("MetaRegistry registers and resolves primitive types")
{
    hq::rtti::MetaRegistry registry;

    const auto* f32Type = registry.GetPrimitiveType(hq::rtti::Typename<hq::f32>());
    REQUIRE(f32Type != nullptr);
    CHECK(f32Type->GetMetaType() == hq::rtti::EType::F32);
    CHECK(f32Type->GetSize() == sizeof(float));

    const auto* i32Type = registry.GetPrimitiveType(hq::rtti::Typename<hq::i32>());
    REQUIRE(i32Type != nullptr);
    CHECK(i32Type->GetMetaType() == hq::rtti::EType::I32);
}

TEST_CASE("MetaRegistry registers classes via ExtractSchema")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FVec2>());
    REQUIRE(cls != nullptr);
    CHECK(cls->Typename().find("FVec2") != std::string_view::npos);
    CHECK(cls->GetNumFields() == 2);

    auto& fields = cls->GetFields();
    CHECK(fields[0].GetFieldName() == "x");
    CHECK(fields[1].GetFieldName() == "y");
}

TEST_CASE("MetaRegistry registers enums")
{
    hq::rtti::MetaRegistry registry;

    registry.AppendEnum(hq::rtti::MetaEnum(
        hq::rtti::Typename<test::EFruit>(),
        sizeof(test::EFruit),
        alignof(test::EFruit),
        {
            HQ_DMETAENUM_VAL(test::EFruit, Apple),
            HQ_DMETAENUM_VAL(test::EFruit, Banana),
            HQ_DMETAENUM_VAL(test::EFruit, Cherry),
        }
    ));

    const auto* meta = registry.GetEnum(hq::rtti::Typename<test::EFruit>());
    REQUIRE(meta != nullptr);
    CHECK(meta->GetValues().size() == 3);
    CHECK(meta->ToString(0) == "Apple");
    CHECK(meta->ToString(1) == "Banana");
    CHECK(meta->ToString(2) == "Cherry");
    CHECK(meta->FromString("Banana") == 1);
}

TEST_CASE("MetaRegistry resolves methods")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FWidget>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FWidget>());
    REQUIRE(cls != nullptr);
    CHECK(cls->GetNumFields() == 2);
    CHECK(cls->GetNumMethods() == 2);

    const auto* setId = cls->GetMethod("SetId");
    REQUIRE(setId != nullptr);
    CHECK_FALSE(setId->IsConst());

    const auto* getId = cls->GetMethod("GetId");
    REQUIRE(getId != nullptr);
    CHECK(getId->IsConst());
}


// ---- MetaClass instance creation ----

TEST_CASE("MetaClass can create instances")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FVec2>());
    REQUIRE(cls != nullptr);

    auto instance = cls->CreateInstance();
    REQUIRE(instance != nullptr);

    auto* vec = static_cast<test::FVec2*>(instance.get());
    CHECK(vec->x == 0.f);
    CHECK(vec->y == 0.f);
}


// ---- MetaCallable ----

TEST_CASE("MetaCallable invokes methods")
{
    test::FWidget widget;
    widget.id = 42;

    auto callable = hq::rtti::MetaCallable::Create(&test::FWidget::GetId);
    int result = callable.Call<int>(&widget);
    CHECK(result == 42);
}

TEST_CASE("MetaCallable invokes mutating methods")
{
    test::FWidget widget;
    widget.id = 0;

    auto callable = hq::rtti::MetaCallable::Create(&test::FWidget::SetId);
    callable.Call<void>(&widget, 99);
    CHECK(widget.id == 99);
}


// ---- Accessor ----

TEST_CASE("Accessor stores name")
{
    hq::rtti::Accessor acc("float", "myField");
    CHECK_FALSE(acc.IsArray());
    CHECK(acc.Name() == "myField");
    CHECK(acc.Type() == "float");
}

TEST_CASE("Accessor stores index")
{
    hq::rtti::Accessor acc("int", size_t(3));
    CHECK(acc.IsArray());
    CHECK(acc.Index() == 3);
    CHECK(acc.Name().empty());
}


// ---- Property ----

TEST_CASE("Property stores and retrieves scalars")
{
    hq::f32 val = 3.14f;
    hq::rtti::Property prop(val);

    CHECK(prop.Type() == hq::rtti::EType::F32);
    CHECK(prop.Get<hq::f32>() == doctest::Approx(3.14f));

    prop.Set(2.72f);
    CHECK(val == doctest::Approx(2.72f));
}

TEST_CASE("Property stores and retrieves strings")
{
    std::string val = "hello";
    hq::rtti::Property prop(val);

    CHECK(prop.Type() == hq::rtti::EType::StrT);
    CHECK(prop.Get<std::string>() == "hello");

    prop.Set(std::string("world"));
    CHECK(val == "world");
}


// ---- Archive serialization ----

namespace
{
    class FieldCollector final : public hq::rtti::IArchive
    {
    public:
        std::vector<std::string> names;

        void Map(hq::rtti::Accessor accessor, hq::rtti::Property property) override
        {
            names.emplace_back(accessor.Name());
        }
    };
}

TEST_CASE("Serialize visits HQMETA fields")
{
    test::FVec2 vec{ 1.f, 2.f };
    FieldCollector collector;

    hq::rtti::Serialize(collector, vec);

    REQUIRE(collector.names.size() == 2);
    CHECK(collector.names[0] == "x");
    CHECK(collector.names[1] == "y");
}

TEST_CASE("Serialize visits HQREFLECT fields")
{
    test::FVec2 vec{ 3.f, 4.f };
    FieldCollector collector;

    // HQREFLECT generates a free-standing Reflect()
    // Serialize dispatches to it via ADL
    hq::rtti::Serialize(collector, vec);

    REQUIRE(collector.names.size() == 2);
    CHECK(collector.names[0] == "x");
    CHECK(collector.names[1] == "y");
}


// ---- EnumToStr ----

TEST_CASE("EnumToStr returns correct string")
{
    CHECK(std::strcmp(hq::rtti::EnumToStr(test::EFruit::Apple), "Apple") == 0);
    CHECK(std::strcmp(hq::rtti::EnumToStr(test::EFruit::Cherry), "Cherry") == 0);
}


// ---- MetaRegistry GetMetaType fallthrough ----

TEST_CASE("GetMetaType finds primitives, classes, and enums")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    registry.AppendEnum(hq::rtti::MetaEnum(
        hq::rtti::Typename<test::EFruit>(),
        sizeof(test::EFruit),
        alignof(test::EFruit),
        { HQ_DMETAENUM_VAL(test::EFruit, Apple) }
    ));
    registry.Resolve();

    CHECK(registry.GetMetaType(hq::rtti::Typename<hq::f32>()) != nullptr);
    CHECK(registry.GetMetaType(hq::rtti::Typename<test::FVec2>()) != nullptr);
    CHECK(registry.GetMetaType(hq::rtti::Typename<test::EFruit>()) != nullptr);
    CHECK(registry.GetMetaType("nonexistent") == nullptr);
}


// ---- Typename ignores aliases ----

typedef test::FVec2 FVec2Alias;
using FVec2Using = test::FVec2;

TEST_CASE("Typename sees through typedef and using aliases")
{
    auto original = hq::rtti::Typename<test::FVec2>();
    auto aliased  = hq::rtti::Typename<FVec2Alias>();
    auto used     = hq::rtti::Typename<FVec2Using>();

    CHECK(original == aliased);
    CHECK(original == used);
}

TEST_CASE("Typename distinguishes different types in different namespaces")
{
    auto a = hq::rtti::Typename<test::FVec2>();
    auto b = hq::rtti::Typename<test::FWidget>();
    CHECK(a != b);
}


// ---- Nested object serialization ----

namespace test
{
    struct FRect
    {
        FVec2 origin;
        FVec2 size;

        HQMETA(origin, size);
    };
}

TEST_CASE("Serialize visits nested object fields")
{
    // A FieldCollector that tracks depth via Obj/Pop
    struct NestedCollector final : hq::rtti::IArchive
    {
        struct Entry { int depth; std::string name; };
        std::vector<Entry> entries;
        int depth = 0;

        bool Obj(hq::rtti::Accessor accessor, uintptr_t& stack, void* data) override
        {
            if (!accessor.Name().empty())
                entries.push_back({ depth, std::string(accessor.Name()) });
            depth++;
            return true;
        }
        void Pop(hq::rtti::Accessor accessor, uintptr_t stack) override { depth--; }
        void Map(hq::rtti::Accessor accessor, hq::rtti::Property property) override
        {
            entries.push_back({ depth, std::string(accessor.Name()) });
        }
    };

    test::FRect rect{ {1.f, 2.f}, {3.f, 4.f} };
    NestedCollector collector;

    hq::rtti::Serialize(collector, rect);

    // origin (obj), origin.x, origin.y, size (obj), size.x, size.y
    REQUIRE(collector.entries.size() == 6);
    CHECK(collector.entries[0].name == "origin");
    CHECK(collector.entries[0].depth == 0);
    CHECK(collector.entries[1].name == "x");
    CHECK(collector.entries[1].depth == 1);
    CHECK(collector.entries[3].name == "size");
    CHECK(collector.entries[3].depth == 0);
}


// ---- Schema size and alignment ----

TEST_CASE("ExtractSchema records correct size and alignment")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FWidget>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FWidget>());
    REQUIRE(cls != nullptr);
    CHECK(cls->GetSize() == sizeof(test::FWidget));
    CHECK(cls->GetAlignment() == alignof(test::FWidget));
}


// ---- Multiple classes + Resolve ----

TEST_CASE("Registry resolves multiple classes and their field types")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    hq::rtti::ExtractSchema<test::FRect>(registry, {});
    hq::rtti::ExtractSchema<test::FWidget>(registry, {});
    registry.Resolve();

    CHECK(registry.GetClass(hq::rtti::Typename<test::FVec2>()) != nullptr);
    CHECK(registry.GetClass(hq::rtti::Typename<test::FRect>()) != nullptr);
    CHECK(registry.GetClass(hq::rtti::Typename<test::FWidget>()) != nullptr);

    // FRect's fields should have their types resolved to MetaClass
    const auto* rect = registry.GetClass(hq::rtti::Typename<test::FRect>());
    REQUIRE(rect != nullptr);
    REQUIRE(rect->GetNumFields() == 2);

    auto& originField = rect->GetFields()[0];
    CHECK(originField.GetFieldName() == "origin");
    const auto* originType = originField.GetMetaType();
    REQUIRE(originType != nullptr);
    CHECK(originType->Typename() == hq::rtti::Typename<test::FVec2>());
}


// ---- MetaClass::Serialize via vtable ----

TEST_CASE("MetaClass::Serialize dispatches through vtable")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FVec2>());
    REQUIRE(cls != nullptr);

    test::FVec2 vec{ 7.f, 8.f };
    FieldCollector collector;

    cls->Serialize(&collector, &vec);

    REQUIRE(collector.names.size() == 2);
    CHECK(collector.names[0] == "x");
    CHECK(collector.names[1] == "y");
}


// ---- CopyCT instance ----

TEST_CASE("MetaClass can copy-construct instances")
{
    hq::rtti::MetaRegistry registry;

    hq::rtti::ExtractSchema<test::FVec2>(registry, {});
    registry.Resolve();

    const auto* cls = registry.GetClass(hq::rtti::Typename<test::FVec2>());
    REQUIRE(cls != nullptr);

    test::FVec2 original{ 5.f, 10.f };
    auto copy = cls->CopyCTInstance(&original);
    REQUIRE(copy != nullptr);

    auto* vec = static_cast<test::FVec2*>(copy.get());
    CHECK(vec->x == 5.f);
    CHECK(vec->y == 10.f);
}

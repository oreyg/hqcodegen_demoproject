/*
 * CodeGen Demo Application
 *
 * Demonstrates the HQCodeGen output using the engine's Introspect library.
 * Uses the real codegen templates that generate ForceLink/ExportSymbols.
 */

#define HQ_DEMO_PRIVATE_API
#include "HQDemo.h"
#include "DemoTypes.h"
#include "DemoEnum.h"

#include "Introspect/MetaRegistry.h"
#include "Introspect/MetaReflect.h"

#include "Archives/PrintArchive.h"
#include "Archives/CountArchive.h"

#include <iostream>

static void PrintSeparator(const char* title)
{
    std::cout << "\n=== " << title << " ===\n\n";
}

static void DemoReflectedClasses(const hq::rtti::MetaRegistry& registry)
{
    PrintSeparator("Reflected Classes");

    auto classes = registry.GetClasses();
    std::cout << "Found " << classes.size() << " reflected classes:\n";
    for (const auto* cls : classes)
    {
        std::cout << "  - " << cls->Typename();
        auto& parents = cls->GetParents();
        if (!parents.empty())
        {
            std::cout << " : ";
            for (size_t i = 0; i < parents.size(); ++i)
            {
                if (i > 0) std::cout << ", ";
                std::cout << parents[i]->Typename();
            }
        }
        std::cout << " [" << cls->GetNumFields() << " fields, "
                  << cls->GetNumMethods() << " methods]\n";
    }
}

static void DemoReflectedEnums()
{
    PrintSeparator("Reflected Enums");

    std::cout << "Enum-to-string conversion:\n";
    std::cout << "  EDirection::North = \"" << demo::ReflectEnum(demo::EDirection::North) << "\"\n";
    std::cout << "  EDirection::West  = \"" << demo::ReflectEnum(demo::EDirection::West) << "\"\n";
    std::cout << "  EColor::Red       = \"" << demo::ReflectEnum(demo::EColor::Red) << "\"\n";
    std::cout << "  EColor::Blue      = \"" << demo::ReflectEnum(demo::EColor::Blue) << "\"\n";
}

static void DemoClassDetails(const hq::rtti::MetaRegistry& registry)
{
    PrintSeparator("Class Details");

    auto classes = registry.GetClasses();
    for (const auto* cls : classes)
    {
        std::cout << cls->Typename() << ":\n";

        auto& fields = cls->GetFields();
        for (const auto& field : fields)
        {
            std::cout << "  field: " << field.GetFieldName()
                      << " (" << field.Typename() << ")\n";
        }

        auto& methods = cls->GetMethods();
        for (const auto& method : methods)
        {
            std::cout << "  method: " << method.GetMethodName()
                      << " -> " << method.GetReturnTypeName()
                      << (method.IsConst() ? " const" : "") << "\n";
        }
        std::cout << "\n";
    }
}

static void DemoArchives()
{
    PrintSeparator("Archive: PrintArchive");

    demo::FVector2D pos{ 10.f, 20.f };
    demo::FColor    color{ 0.2f, 0.4f, 0.6f, 1.0f };
    demo::FTransform transform{ 5.f, 10.f, 45.f, 2.f };

    hq::rtti::PrintArchive printer;

    std::cout << "FVector2D:\n";
    hq::rtti::Serialize(printer, pos);

    std::cout << "\nFColor:\n";
    hq::rtti::Serialize(printer, color);

    std::cout << "\nFTransform:\n";
    hq::rtti::Serialize(printer, transform);

    PrintSeparator("Archive: CountArchive");

    hq::rtti::CountArchive counter;

    counter.count = 0;
    hq::rtti::Serialize(counter, pos);
    std::cout << "FVector2D field count: " << counter.count << "\n";

    counter.count = 0;
    hq::rtti::Serialize(counter, color);
    std::cout << "FColor field count:    " << counter.count << "\n";

    counter.count = 0;
    hq::rtti::Serialize(counter, transform);
    std::cout << "FTransform field count: " << counter.count << "\n";
}

int main()
{
    std::cout << "HQCodeGen Demo\n";
    std::cout << "==============\n";

    // Initialize MetaRegistry and populate it via generated ExportSymbols
    hq::rtti::MetaRegistry registry;
    HQExportSymbols(&registry);
    registry.Resolve();

    DemoReflectedClasses(registry);
    DemoReflectedEnums();
    DemoClassDetails(registry);
    DemoArchives();

    std::cout << "\nDone.\n";
    return 0;
}

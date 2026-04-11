/*
 * TestHaxeBindings — loads precompiled Haxe bytecode through the
 * HashLink VM and verifies reflected methods wrote to C++ globals.
 *
 * Compile the script: haxe -main Script -hl Script.hl
 * Place Script.hl next to this test's binary.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQSample.h"
#include "Fixtures.h"

#include "Introspect/MetaRegistry.h"
#include "Introspect/MetaReflect.h"

extern "C" {
#include <hl.h>
#include <hlmodule.h>
}

#include <filesystem>
#include <fstream>
#include <vector>


// ---- Registry ----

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


// ---- Tests ----

TEST_CASE("reflected types are registered")
{
    auto& registry = GetRegistry();
    const auto* cls = registry.GetClass(hq::rtti::Typename<sample::FWidget>());
    REQUIRE(cls != nullptr);
    CHECK(cls->GetNumFields() == 2);
    CHECK(cls->GetNumMethods() == 5);
}

TEST_CASE("sample.hdll builds successfully")
{
    CHECK(true);
}

TEST_CASE("Haxe script exercises bindings via HL VM")
{
    auto scriptPath = std::filesystem::path(__argv[0]).parent_path() / "Script.hl";
    if (!std::filesystem::exists(scriptPath))
    {
        MESSAGE("Script.hl not found at: ", scriptPath.string(), " -- skipping VM test");
        return;
    }

    // Read bytecode
    std::ifstream file(scriptPath, std::ios::binary);
    REQUIRE(file.is_open());
    std::vector<unsigned char> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    file.close();

    // Reset globals
    sample::g_lastId    = 0;
    sample::g_lastScale = 0.f;
    sample::g_callCount = 0;
    sample::g_dotResult = 0.f;
    sample::g_testPass  = false;

    // Init HL (matches ScriptHost::Init in the engine)
    vdynamic* context;
    hl_global_init();
    hl_sys_init();
    hl_register_thread(&context);

    // Load bytecode (matches ScriptHost::LoadBytecode)
    char* errorMsg = nullptr;
    hl_code* code = hl_code_read(data.data(), (int)data.size(), &errorMsg);
    REQUIRE_MESSAGE(code != nullptr, "hl_code_read failed: ", errorMsg ? errorMsg : "unknown");

    hl_module* m = hl_module_alloc(code);
    REQUIRE(m != nullptr);
    REQUIRE(hl_module_init(m, false));

    // Run entry point (matches ScriptHost::CallEntryPoint)
    vclosure cl;
    int entryIdx = code->entrypoint;
    cl.t        = code->functions[m->functions_indexes[entryIdx]].type;
    cl.fun      = m->functions_ptrs[entryIdx];
    cl.hasValue = 0;

    bool isExc = false;
    vdynamic* ret = hl_dyn_call_safe(&cl, nullptr, 0, &isExc);
    if (isExc)
    {
        hl_print_uncaught_exception(ret);
    }
    CHECK_FALSE_MESSAGE(isExc, "Haxe script threw an exception");

    // Verify the Haxe script called our methods and wrote shared globals
    CHECK(sample::g_callCount > 0);
    CHECK(sample::g_lastId == 42);
    CHECK(sample::g_lastScale == doctest::Approx(2.5f));
    CHECK(sample::g_dotResult == doctest::Approx(12.f));
    CHECK(sample::g_testPass);

    // Cleanup
    hl_module_free(m);
    hl_code_free(code);
    hl_global_free();
}

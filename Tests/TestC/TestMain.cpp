/*
 * Copyright (c) 2026 Hokku Project
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "HQInherit.h"

#include <algorithm>

TEST_CASE("HQCLASS inheriting from HQMETA sees parent fields")
{
    auto fields = GetFields_Inherit("sample::FDerived");
    REQUIRE(fields.size() == 3);
    CHECK(fields[0] == "baseX");
    CHECK(fields[1] == "baseY");
    CHECK(fields[2] == "derivedZ");
}

TEST_CASE("HQCLASS inheriting from HQREFLECT sees parent fields")
{
    auto fields = GetFields_Inherit("sample::FFreeDerived");
    REQUIRE(fields.size() == 2);
    CHECK(fields[0] == "freeA");
    CHECK(fields[1] == "freeB");
}

TEST_CASE("HQCLASS inheriting from HQCLASS sees parent fields")
{
    auto fields = GetFields_Inherit("sample::FLevel2");
    REQUIRE(fields.size() == 2);
    CHECK(fields[0] == "l1");
    CHECK(fields[1] == "l2");
}

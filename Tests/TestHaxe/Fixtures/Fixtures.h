/*
 * Fixtures for testing HashLink binding generation.
 * Methods write to globals so tests can verify Haxe called them.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

#ifdef HQ_TEST_GLOBALS_DLL
    #ifdef HQ_TEST_GLOBALS_EXPORT
        #define HQ_TEST_API __declspec(dllexport)
    #else
        #define HQ_TEST_API __declspec(dllimport)
    #endif
#else
    #define HQ_TEST_API
#endif

namespace sample
{

    // Globals that Haxe writes to via reflected methods
    HQ_TEST_API extern int   g_lastId;
    HQ_TEST_API extern float g_lastScale;
    HQ_TEST_API extern int   g_callCount;
    HQ_TEST_API extern float g_dotResult;
    HQ_TEST_API extern float g_testPass;

    struct FWidget
    {
        int   id    = 0;
        float scale = 1.f;

        void SetId(int newId)
        {
            id = newId;
            g_lastId = newId;
            g_callCount++;
        }

        int GetId() const
        {
            return id;
        }

        void SetScale(float s)
        {
            scale = s;
            g_lastScale = s;
            g_callCount++;
        }

        float GetScale() const
        {
            return scale;
        }

        void SetResult(bool pass)
        {
            g_testPass = pass;
        }

        HQMETA(id, scale)
        HQMETHODS(SetId, GetId, SetScale, GetScale, SetResult)
    };

    inline float Dot(float a, float b)
    {
        g_dotResult = a * b;
        g_callCount++;
        return g_dotResult;
    }

    HQFUNCTION(Dot)

} // namespace sample

/*
 * Sample header with HQENUM for testing CodeGen output.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

namespace sample
{
    enum class EDirection
    {
        North,
        South,
        East,
        West
    };

    HQENUM(EDirection);

} // namespace sample

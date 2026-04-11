/*
 * Demo reflected enums for CodeGen demonstration.
 */

#pragma once

#include "HQTypes.h"
#include "HQRTTI.h"

namespace demo
{

    enum class EDirection
    {
        North,
        South,
        East,
        West
    };

    HQENUM(EDirection);

    enum class EColor
    {
        Red,
        Green,
        Blue,
        Yellow,
        White,
        Black
    };

    HQENUM(EColor);

} // namespace demo

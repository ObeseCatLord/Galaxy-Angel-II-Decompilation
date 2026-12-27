#pragma once
#include "ga2/fpu.h"

namespace ga2::map_effects
{
    // Map extents are stored in world units. Collision queries use grid coordinates.
    inline constexpr float worldUnitsPerGridUnit = 1000.0f;
    inline float gridExtent(float worldExtent)
    {
        return ::ga2::fdivS(worldExtent, worldUnitsPerGridUnit);
    }
}

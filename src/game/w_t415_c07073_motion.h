#pragma once

// C07073's initial delay and translation, shared by the Zettai and Mugen-2 listings.
#include "ga2/ee.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t415 {
// Returns true when the positive delay consumes this entire update. The original
// does not use the remainder of dt when the countdown crosses zero.
inline bool advanceInitialMotion(uint32_t self, float dt)
{
    const float delay = ::ga2::load<float>(self + 0x148u);
    if (0.f < delay) {
        ::ga2::store<float>(self + 0x148u, delay - dt);
        return true;
    }
    const float speed = ::ga2::load<float>(self + 0xd0u);
    const float dx = ::ga2::load<float>(self + 0xc0u) * speed;
    const float dy = ::ga2::load<float>(self + 0xc4u) * speed;
    const float dz = ::ga2::load<float>(self + 0xc8u) * speed;
    const float x = ::ga2::load<float>(self + 0x70u);
    const float y = ::ga2::load<float>(self + 0x74u);
    const float z = ::ga2::load<float>(self + 0x78u);
    ::ga2::store<float>(self + 0x148u, 0.f);
    ::ga2::store<float>(self + 0x70u, x + dx * dt);
    ::ga2::store<float>(self + 0x74u, y + dy * dt);
    ::ga2::store<float>(self + 0x78u, z + dz * dt);
    return false;
}
}
GA2_END_DISC_NS

// Wave t186, axl: a position-only entry of the strip vertex writer. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x002317e0, mugen-1 0x0024b238, mugen-2 0x00233290, eigou-1 0x00257f40, eigou-2 0x0024c2a8; cluster C04765
// Appends the vertex (x, y, z) with w = 1 (C04762) and returns its result. The routine behind it is not part of this
// function. Frame 0x10.
int32_t Axl_AddChunkPoint_C04765(float x, float y, float z)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
    }
    return Axl_AddChunkVertex_C04762(x, y, z, 1.0f);
}
GA2_END_DISC_NS

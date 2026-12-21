// Wave t141, game (part 2): C02024, the state step that re-rolls a random offset vector around one of five table rows.
// Names are descriptive (no symbols); every number that differs between the discs is a data address.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t141.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::floatFromBits;
using ::ga2::gptr;

// orig zettai 0x00178598, mugen-1 0x00183310, mugen-2 0x0017a038, eigou-1 0x00187230, eigou-2 0x00183e30; cluster C02024
// Descriptive name: Game_QueueTreeAt5CAndClear_C02041(self) first. When bit 0 of the word +0x50 is set the state word +0x48 becomes 7.
// Otherwise the 0x50 bytes of the global table (five rows of four floats, copied to the frame by ld/sd pairs) are taken, the row
// number is the word +0x4c modulo 5 (unsigned divu), and the floats +0xd0 .. +0xd8 each become row[i] + (float)(int)r / 2147483520.0
// * scale - scale * 0.5 with r = Axl_NextRandomFromGlobalState() (scale: global float kData_Float_C02024_Scale_t141, re-read
// every time); a last random number sets +0xf4 = (float)(int)r / 2147483520.0 + 0.5 and +0x48 := 2. Void.
// Frame 0x90: table copy +0 .. +0x4f, s0 +0x50, s1 +0x58, s2 +0x60, s3 +0x68, s4 +0x70, ra +0x78, f20 +0x80, f21 +0x88.
void Game_RerollOffsetsFromRow_C02024(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x50, w114::kS0);
    w114::save(frame, 0x58, w114::kS1);
    w114::save(frame, 0x60, w114::kS2);
    w114::save(frame, 0x68, w114::kS3);
    w114::save(frame, 0x70, w114::kS4);
    w114::save(frame, 0x78, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x88u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    ::ga2::store<uint32_t>(frame.addr() + 0x80u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if ((field<uint32_t>(self, 0x50) & 1u) != 0u)
    {
        Game_QueueTreeAt5CAndClear_C02041(self);
        field<uint32_t>(self, 0x48) = 7u;
        return;
    }
    Game_QueueTreeAt5CAndClear_C02041(self);
    for (uint32_t o = 0; o < 0x50u; o += 8u)
        ::ga2::store<uint64_t>(frame.addr() + o, ::ga2::load<uint64_t>(kData_Table_C02024_Rows_t141 + o));
    const float f21 = floatFromBits(0x4EFFFFFFu); // 2147483520.0
    const float f20 = floatFromBits(0x3F000000u); // 0.5
    uint32_t row = frame.addr() + ((field<uint32_t>(self, 0x4C) % 5u) << 4);
    uint32_t out = self.addr + 0xD0u;
    int32_t counter = 2;
    do
    {
        --counter;
        const int32_t random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
        const float scale = at<float>(kData_Float_C02024_Scale_t141);
        float f0 = static_cast<float>(random);
        float f1 = at<float>(row);
        const float f3 = scale * f20;
        row += 4u;
        f0 = f0 / f21;
        f0 = f0 * scale;
        f1 = f1 + f0;
        f1 = f1 - f3;
        at<float>(out) = f1;
        out += 4u;
    } while (counter >= 0);
    const int32_t last = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
    float f0 = static_cast<float>(last);
    field<uint32_t>(self, 0x48) = 2u;
    f0 = f0 / f21;
    f0 = f0 + f20;
    at<float>(self.addr + 0xF4u) = f0;
}

GA2_END_DISC_NS

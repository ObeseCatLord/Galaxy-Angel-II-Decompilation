// Wave t211, game: the screen flip effect's step (CSLGEffectFlip).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00169ca8, mugen-1 0x001746d8, mugen-2 0x0016b748, eigou-1 0x00178398, eigou-2 0x001751f8; cluster C01828
// CSLGEffectFlip, slot 2. A new mode (+0x164) is taken into +0x160 and marked (+0x168). Mode 0: a marked change clears
// slot header 0. Mode 1: a marked change draws 3..5 random rows (+0x16C.., count +0x180), then the jitter snapshot is
// drawn and the timer +0x184 counts down by dt; at zero the effect's words are cleared. Other modes do nothing.
void CSLGEffectFlip_vfn_2(gptr<void> self, float dt)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    ::ga2::store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t wanted = ::ga2::load<uint32_t>(me + 0x164u);
    uint32_t mode = ::ga2::load<uint32_t>(me + 0x160u);
    if (mode != wanted)
    {
        ::ga2::store<uint32_t>(me + 0x160u, wanted);
        ::ga2::store<uint32_t>(me + 0x168u, 1u);
        mode = wanted;
    }
    if (mode == 0u)
    {
        if (::ga2::load<uint32_t>(me + 0x168u) != 0u)
        {
            Axl_SetSlotHeader(0u, 0u);
            ::ga2::store<uint32_t>(me + 0x168u, 0u);
        }
        return;
    }
    if (mode != 1u)
        return;
    int32_t count;
    if (::ga2::load<uint32_t>(me + 0x168u) == 0u)
        count = ::ga2::load<int32_t>(me + 0x180u);
    else
    {
        count = static_cast<int32_t>(Common_RandomNext31()) % 3 + 3;
        ::ga2::store<int32_t>(me + 0x180u, count);
        if (count > 0)
        {
            uint32_t row = me + 0x16cu;
            int32_t n = 0;
            do
            {
                const int32_t line = static_cast<int32_t>(Common_RandomNext31()) % 0x1e0;
                ++n;
                ::ga2::store<int32_t>(row, line);
                count = ::ga2::load<int32_t>(me + 0x180u);
                row += 4u;
            } while (n < count);
        }
        ::ga2::store<uint32_t>(me + 0x168u, 0u);
    }
    Game_DrawJitterSnapshot_C01614(gptr<int32_t>(me + 0x16cu), count);
    const float left = ::ga2::load<float>(me + 0x184u) - dt;
    ::ga2::store<float>(me + 0x184u, left);
    if (left <= 0.0f)
    {
        ::ga2::store<float>(me + 0x184u, 0.0f);
        Game_ClearWords184And164_C01832(self);
    }
}

GA2_END_DISC_NS

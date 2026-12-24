// t281: setters for three float arrays indexed by the words at +0x54.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    void set281(gptr<void> self, uint64_t key, float value, uint32_t offset)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        const int32_t count = load<int32_t>(self.addr + 0x50u);
        for (int32_t i = 0; i < count; ++i)
        {
            const int32_t word = load<int32_t>(self.addr + 0x54u + static_cast<uint32_t>(i) * 4u);
            if (static_cast<uint64_t>(static_cast<int64_t>(word)) == key)
            {
                store<float>(self.addr + offset + static_cast<uint32_t>(i) * 4u, value < 0.0f ? 0.0f : value);
                Game_UpdateGroupReferences_C01474(self);
                return;
            }
        }
    }
}

// orig mugen-1 0x15dc98, eigou-1 0x15fcf8, eigou-2 0x15e6c8; cluster C01492
void Game_SetGroupFloatCC_C01492(gptr<void> self, uint64_t key, float value)
{
    set281(self, key, value, 0xccu);
}

// orig mugen-1 0x15dda0, eigou-1 0x15fe00, eigou-2 0x15e7d0; cluster C01493
void Game_SetGroupFloatF4_C01493(gptr<void> self, uint64_t key, float value)
{
    set281(self, key, value, 0xf4u);
}

// orig mugen-1 0x15dea8, eigou-1 0x15ff08, eigou-2 0x15e8d8; cluster C01494
void Game_SetGroupFloat11C_C01494(gptr<void> self, uint64_t key, float value)
{
    set281(self, key, value, 0x11cu);
}
#endif
GA2_END_DISC_NS

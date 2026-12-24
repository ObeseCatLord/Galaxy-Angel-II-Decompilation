#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x157ae8, mugen-2 0x159580; cluster C06780
// Set the first matching group's value to the signed mode clamped to 0..5.
void Game_SetGroupMode_C06780(gptr<void> self, uint64_t value, int64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kRa);
    const int32_t n=load<int32_t>(self.addr+0x50u);
    for(int32_t i=0;i<n;++i)
    {
        const int32_t key=load<int32_t>(self.addr+0x54u+4u*static_cast<uint32_t>(i));
        if(static_cast<uint64_t>(static_cast<int64_t>(key))!=value) continue;
        const uint32_t v=mode<0 ? 0u : mode>5 ? 5u : static_cast<uint32_t>(mode);
        store<uint32_t>(self.addr+0x7cu+4u*static_cast<uint32_t>(i),v);
        Game_UpdateGroupReferences_C06775(self);
        return;
    }
}
#endif

// orig zettai 0x17c9b8, mugen-1 0x1876e8, mugen-2 0x17e458, eigou-1 0x18b630, eigou-2 0x188208; cluster C02107
// Set the state words and notify voice 0x2b with the position at the end of the object header.
void Game_SetActiveAndNotify_C02107(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kRa);
    (void)Game_ClearAndSetWords_C02108(self);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t pos=0x180u;
#else
    constexpr uint32_t pos=0x190u;
#endif
    const uint64_t position=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr+pos)));
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(0x2bu),position);
#else
    Game_UpdateVoiceReference_C01873(gptr<void>(0x2bu),position);
#endif
}
GA2_END_DISC_NS

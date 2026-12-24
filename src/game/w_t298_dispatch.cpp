#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include <optional>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x165488, mugen-1 0x16f730, mugen-2 0x166f28, eigou-1 0x1733f8, eigou-2 0x170250; cluster C01703
// Route states zero and three to their respective model dispatchers.
void Game_DispatchSystemModel_C01703(gptr<void> other,uint64_t mode)
{
    std::optional<::ga2::GuestFrame> f(std::in_place,0x10u);
    w114::save(*f,0u,w114::kRa);
    const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t state=0x448u, zero=0x514u, three=0x520u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x4f0u, zero=0x5c4u, three=0x5d0u;
#else
    constexpr uint32_t state=0x450u, zero=0x524u, three=0x530u;
#endif
    const uint32_t value=load<uint32_t>(system+state);
    if(value==0u)
    {
        f.reset();
        Game_DispatchModelState_C02562(gptr<void>(load<uint32_t>(system+zero)),other,mode);
    }
    else if(value==3u)
        Game_DispatchModelUpdate_C02698(gptr<void>(load<uint32_t>(system+three)),other,mode);
}

// orig zettai 0x179c70, mugen-1 0x184968, mugen-2 0x17b710, eigou-1 0x188888, eigou-2 0x185488; cluster C02054
// Exchange the two arguments for the indexed collision effect.
void Game_SwapCollisionEffect_C02054(gptr<void> index,gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kRa);
    Game_EmitIndexedCollisionEffect_C02055(self,index);
}

// orig zettai 0x1f8948, mugen-1 0x211f00, mugen-2 0x1fa3f0, eigou-1 0x21e598, eigou-2 0x212c60; cluster C03971
// Copy the two words and the high bit of the flag byte into the output.
uint32_t Game_ReadRenderState_C03971(gptr<void> self,gptr<void> out)
{
    store<uint32_t>(out.addr,load<uint32_t>(self.addr+0x74u));
    store<uint32_t>(out.addr+4u,load<uint32_t>(self.addr+0x78u));
    store<uint32_t>(out.addr+8u,load<uint8_t>(self.addr+4u)>>7);
    return 1u;
}

#if GA2_FAMILY_IS(B) || GA2_DISC_IS(EIGOU_1)
// orig mugen-1 0x183020, eigou-1 0x186f40, eigou-2 0x183b40; cluster C02021
// Finish the shot after the linked target stops being active.
void Game_FinishLinkedShot_C02021(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x48u)==3u) return;
    const uint32_t target=load<uint32_t>(s+0x54u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t valid=0x3ecu, hp=0x208u;
#else
    constexpr uint32_t valid=0x3bcu, hp=0x204u;
#endif
    if(target && load<uint32_t>(target+valid) && load<int32_t>(target+hp)>0) return;
    const uint32_t shot=load<uint32_t>(s+0x58u);
    if(load<uint32_t>(shot+0xd0u))
        (void)Game_CreateMappedModelEffect_C02462(gptr<void>(s+0xa0u),0xffffffffu,gptr<void>(0u),1u,0.5f,1.5f);
    store<uint32_t>(load<uint32_t>(s+0x58u)+0xd0u,0u);
    Game_QueueTreeAt5CAndClear_C02041(self);
    store<uint32_t>(s+0x48u,3u);
}
#endif
GA2_END_DISC_NS

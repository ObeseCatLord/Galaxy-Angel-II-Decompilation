#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

#if GA2_DISC_IS(EIGOU_1)
namespace {
uint64_t select298(gptr<void> self,uint64_t active)
{
    const int32_t index=Common_GetIndexedByte2B(self,0u);
    int32_t selected=index;
    if(selected<0)
    {
        const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
        const int32_t fallback=load<int32_t>(system+0x5f8u);
        if(fallback) selected=fallback;
    }
    if(selected>=0)
        Game_MoveModelSlot_C01649(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)),selected,active);
    return 0u;
}
}
// orig eigou-1 0x1c7d70; cluster C02868
// Select an indexed slot, using the current fallback when the byte is negative.
uint64_t Game_SelectModelSlot_C02868(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kRa);
    return select298(self,1u);
}
// orig eigou-1 0x1c7dc0; cluster C02869
// Deselect an indexed slot with the same fallback rule.
uint64_t Game_DeselectModelSlot_C02869(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kRa);
    return select298(self,0u);
}
#else
namespace {
void move298(gptr<void> self,uint64_t active)
{
    const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const int32_t index=Common_GetIndexedByte2(self,0u);
#if GA2_FAMILY_IS(A)
    Game_MoveModelSlot_C06805(gptr<void>(system),index,active);
#else
    Game_MoveModelSlot_C07291(gptr<void>(system),index,active);
#endif
}
}
// orig zettai 0x1bd7f8, mugen-1 0x1c0b18, mugen-2 0x1bf298, eigou-2 0x1c16b0; cluster C07159
// Move the indexed model into the active list.
uint64_t Game_ActivateIndexedModel_C07159(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    move298(self,1u);
    return 0u;
}
// orig zettai 0x1bd838, mugen-1 0x1c0b58, mugen-2 0x1bf2d8, eigou-2 0x1c16f0; cluster C07160
// Move the indexed model out of the active list.
uint64_t Game_DeactivateIndexedModel_C07160(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kS0); w114::save(f,8u,w114::kRa);
    move298(self,0u);
    return 0u;
}
#endif
GA2_END_DISC_NS

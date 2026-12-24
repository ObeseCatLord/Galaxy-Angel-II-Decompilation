#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t12.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x165188, mugen-1 0x16f418, mugen-2 0x166c28, eigou-1 0x1730d0, eigou-2 0x16ff38; cluster C01687
// Update event slots and advance the object's state.
void C01687(::ga2::gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 16); w114::save(frame, 8, 31);
    Game_UpdateEventSlots_C01813(::ga2::gptr<void>(::ga2::load<uint32_t>(kData_Word_2cca70)), dt);
    constexpr uint32_t stateOffset = GA2_FAMILY_IS(A) ? 0x16c : 0x170;
    ::ga2::store<uint32_t>(self.addr + stateOffset, 6);
}

// orig zettai 0x179ea8, mugen-1 0x184ba0, mugen-2 0x17b948, eigou-1 0x188ac0, eigou-2 0x1856c0; cluster C02061
// Forward the time and targets to the paired update.
void C02061(float time, ::ga2::gptr<void> self, ::ga2::gptr<void> target)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 31);
    C02062(time, self, target);
}
GA2_END_DISC_NS

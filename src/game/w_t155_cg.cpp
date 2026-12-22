// Wave t155, game: a Cg list reset of the battle holder (zettai and mugen-2 only).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::field;

// orig zettai 0x001767e0, mugen-2 0x00178280; cluster C06867
// descriptive name: when the state word +0x16c is 4, the game object's slot objects get the model column word 1
// (C01669 with the game object pointer in a0 and 1 in a1); the two Cg lists at +0xaf0 and +0xb14 are hidden; word +0xaec = 1,
// +0xb38 = 0, +0xae8 = 0. Frame 0x10 (s0 +0, ra +8).
void Game_ResetSlotCgLists_C06867(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0, w114::kS0);
    w114::save(frame, 0x8, w114::kRa);
    if (field<uint32_t>(self, 0x16Cu) == 4u)
    {
        const uint32_t game = ::ga2::load<uint32_t>(kData_Ptr_C01669_Game_t146);
        Game_UpdateSlotObjectsAndQueueTrees_C01669(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(game))), 1u);
    }
    Game_SetCgListVisibleW458(gptr<void>(self.addr + 0xAF0u), 0);
    Game_SetCgListVisibleW458(gptr<void>(self.addr + 0xB14u), 0);
    field<uint32_t>(self, 0xAECu) = 1u;
    field<uint32_t>(self, 0xB38u) = 0u;
    field<uint32_t>(self, 0xAE8u) = 0u;
}

GA2_END_DISC_NS

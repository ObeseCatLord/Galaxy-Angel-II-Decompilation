// Wave t109, game: the type setters of the Cg list (companions of the wave t3 Cg list functions, same layout: begin / end of a
// vector of object pointers at +4 / +8; the manager comes from the global game pointer, on zettai and mugen-2 by Game_GetWord458, on
// the other discs as the word +0x460 (+0x500 on eigou-1) of the game object) and the zeroing constructor C04103. Names descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001636e8, eigou-1 0x00165730, eigou-2 0x00164160; cluster C01639
// descriptive name: Common_SetTypeNibble_C00613(manager, object, type) for every object pointer of the vector at +4 .. +8 (type is
// a1 passed through whole). The end word and the global game pointer are read again every pass.
void Game_SetTypeNibbleOfListObjects_C01639(gptr<void> self, uint32_t type)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(EIGOU_1)
        const int32_t manager = field<int32_t>(game, 0x500);
#else
        const int32_t manager = field<int32_t>(game, 0x460);
#endif
        const int32_t object = field<int32_t>(gptr<void>(cur), 0);
        cur += 4u;
        (void)Common_SetTypeNibble_C00613(static_cast<int64_t>(manager), static_cast<uint64_t>(static_cast<int64_t>(object)), type);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x001ca7c0, mugen-2 0x001cc260; cluster C07189
// descriptive name: the zettai / mugen-2 form of C01639 (manager = Game_GetWord458 of the game object, called every pass before
// the element word is read).
void Game_SetTypeNibbleOfListObjectsW458_C07189(gptr<void> self, uint32_t type)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    do
    {
        const uint32_t manager = Game_GetWord458(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)));
        const int32_t object = field<int32_t>(gptr<void>(cur), 0);
        (void)Common_SetTypeNibble_C00613(static_cast<int64_t>(static_cast<int32_t>(manager)),
                                          static_cast<uint64_t>(static_cast<int64_t>(object)), type);
        cur += 4u;
    } while (cur != field<uint32_t>(self, 8));
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x00219ea0, eigou-1 0x00226aa0, eigou-2 0x0021af10; cluster C04103
// descriptive name: zeroing constructor of a 0x6c byte block: words +0 / +4, +0x20 .. +0x30 cleared (+0x30 first of the pair that
// precedes the call), Common_FixString30_Init on the member at +0x34, then +0x68, +0x60, +0x64 and the six words +8 .. +0x1c cleared.
void Game_InitBlockWithFixString30_C04103(gptr<void> self)
{
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    Common_FixString30_Init(gptr<void>(self.addr + 0x34u));
    field<uint32_t>(self, 0x68) = 0u;
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x64) = 0u;
    uint32_t cell = self.addr + 8u;
    for (int32_t i = 0; i != 6; ++i)
    {
        *gptr<uint32_t>(cell) = 0u;
        cell += 4u;
    }
}
#endif
GA2_END_DISC_NS

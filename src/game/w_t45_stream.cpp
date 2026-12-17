// Wave t45, game: the stream table copy of C02806 and the Cg list step of C02736 (mugen-1, eigou-1 and eigou-2 only).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t45.h"
#include "ga2/field.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001beea8, eigou-1 0x001c49e0, eigou-2 0x001bfa40; cluster C02806
// descriptive name: index = Common_GetIndexedByte2 (2B on eigou-1) of self at 0, replaced by the signed byte of the game
// object (+0x554, +0x5fc on eigou-1) when it is negative; the record is the word +0x10 of the object the word +0xc of
// kData_OutputGlobalPtr_2b6640 points to. The six floats of the stream table (Common_GetTableFloat 0..5) and its word 6
// (Common_GetTableWord, sign extended into the 64 bit flag) are handed to Game_StoreTriples_C02945. Returns 0.
uint32_t Game_StoreStreamTriples_C02806(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kByteOff = 0x5fcu;
    int32_t index = Common_GetIndexedByte2B(self, 0u);
#else
    constexpr uint32_t kByteOff = 0x554u;
    int32_t index = Common_GetIndexedByte2(self, 0u);
#endif
    if (index < 0)
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        index = field<int8_t>(game, kByteOff);
    }
    const gptr<void> out(at<uint32_t>(kData_OutputGlobalPtr_2b6640));
    const gptr<void> record(field<uint32_t>(gptr<void>(field<uint32_t>(out, 0xc)), 0x10));
    const gptr<uint32_t> s(self.addr);
    const float a = Common_GetTableFloat(s, 0);
    const float b = Common_GetTableFloat(s, 1);
    const float c = Common_GetTableFloat(s, 2);
    const float d = Common_GetTableFloat(s, 3);
    const float e = Common_GetTableFloat(s, 4);
    const float f = Common_GetTableFloat(s, 5);
    const uint32_t word = Common_GetTableWord(s, 6);
    Game_StoreTriples_C02945(record, static_cast<uint32_t>(index),
                             static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))), a, b, c, d, e, f);
    return 0u;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001bb698, eigou-1 0x001c1100, eigou-2 0x001bc230; cluster C02736
// descriptive name: the Cg list at self + 0x60 (object table pointer +4 of it, index +0x10, time float +0x24 of it) is stamped
// with Cg_SetTime(time, the Cg manager of the game object (+0x460, +0x500 on eigou-1), the indexed object). Then by the
// game object's mode word (+0x450, +0x4f0 on eigou-1): 0 clears the time and hides the list (Game_SetCgListVisible(list, 0));
// 1 and 2 hide it; 3 adds dt to the time (clamped to 0.25f at the top) and hides it; any other mode does nothing.
// The original tail-calls the hide function (it is void).
void Game_StepCgListByMode_C02736(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManagerOff = 0x500u, kModeOff = 0x4f0u;
#else
    constexpr uint32_t kManagerOff = 0x460u, kModeOff = 0x450u;
#endif
    const gptr<void> list(self.addr + 0x60u);
    const uint32_t slot = field<uint32_t>(list, 4) + (field<uint32_t>(list, 0x10) << 2);
    const float t = field<float>(list, 0x24);
    const gptr<void> game0(at<uint32_t>(kData_GamePtr_2cca6c));
    const uint32_t obj = field<uint32_t>(gptr<void>(slot), 0);
    Cg_SetTime(t, gptr<void>(field<uint32_t>(game0, kManagerOff)), gptr<void>(obj));
    const gptr<void> game1(at<uint32_t>(kData_GamePtr_2cca6c));
    const int32_t mode = field<int32_t>(game1, kModeOff);
    if (mode == 1 || mode == 2)
    {
        Game_SetCgListVisible(list, 0);
    }
    else if (mode == 0)
    {
        field<uint32_t>(list, 0x24) = 0u;
        Game_SetCgListVisible(list, 0);
    }
    else if (mode == 3)
    {
        float f = field<float>(list, 0x24) + dt;
        const float quarter = ::ga2::floatFromBits(0x3e800000u);
        field<float>(list, 0x24) = f;
        if (quarter <= f)
            field<float>(list, 0x24) = quarter;
        Game_SetCgListVisible(list, 0);
    }
}
#endif
GA2_END_DISC_NS

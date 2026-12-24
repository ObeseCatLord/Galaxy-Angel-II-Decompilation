// Wave t340: create an effect from the resource database.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
uint32_t resourceDb340()
{
    uint32_t db = load<uint32_t>(kData_Ptr_ResourceDb_C04209_t166);
    if (db == 0u)
    {
        db = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kData_Ptr_ResourceDb_C04209_t166, db);
    }
    return db;
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1d6078, mugen-2 0x1d7b20; cluster C07194
// Allocate an image record for the selected resource and apply the requested bit.
gptr<void> Game_CreateModelEffect_C07194(uint64_t key, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 31u);
    const uint32_t table = Game_FindIntMapValue3236(gptr<void>(resourceDb340()), static_cast<int32_t>(key));
    const auto data = Game_AddressOfData3232();
    const auto name = Game_FindFixString30ByKey_C03218(gptr<void>(table), static_cast<uint32_t>(flags), 1u);
    if (!name.addr)
        return gptr<void>(0u);
    const auto effect = C00059(0xa4u);
    Game_ClearHalfAndThreeWords_C07192(effect);
    (void)Game_LoadImageRecord_C03306(effect, gptr<const char>(name.addr), gptr<const char>(data.addr));
    if ((flags & 0x4000u) != 0u)
        Game_SetObjectWordBit2_C03319(effect, 1u);
    return effect;
}
#else
// orig mugen-1 0x1ee2b8, eigou-1 0x1f8368, eigou-2 0x1eee98; cluster C03407
// Load the image record and apply the requested transition and state bits in order.
gptr<void> Game_CreateAdvEffect_C03407(uint64_t key, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 31u);
    const uint32_t table = Game_FindIntMapValue3236(gptr<void>(resourceDb340()), static_cast<int32_t>(key));
    if (table == 0u)
        return gptr<void>(0u);
    const auto data = Game_AddressOfData3232();
    const auto name = Game_FindFixString30ByKey_C03218(gptr<void>(table), static_cast<uint32_t>(flags), 1u);
    if (!name.addr)
        return gptr<void>(0u);
    const auto effect = C00059(0xb0u);
    Game_ClearWords0To1C_Halves40And42(effect);
    (void)Game_LoadImageRecord_C03306(effect, gptr<const char>(name.addr), gptr<const char>(data.addr));
    if ((flags & 0x10000u) != 0u)
        Game_SetObjectWordBit2_C03319(effect, 1u);
    if ((flags & 0x20000u) != 0u)
        Game_SetBit1OfWord0AndTimer(effect, 1, 1);
    else if ((flags & 0x40000u) != 0u)
        Game_SetBit4OfWord0AndTimer(effect, 1, 1);
#if GA2_DISC_IS(EIGOU_1)
    // This disc tests a word subtraction as an unsigned 64-bit register.
    const uint32_t shifted = static_cast<uint32_t>(flags) - 0x80000u;
    const uint64_t range = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(shifted)));
    if (range <= 0xf80000u)
        Game_SetFlagAndPickIndexByMask_C03321(effect, static_cast<uint32_t>(flags));
    if ((flags & 0x2000000u) != 0u)
        Game_C03322(effect, 1);
#else
    if (static_cast<int64_t>(flags) > 0x7ffff)
        Game_SetFlagAndPickIndexByMask_C03321(effect, static_cast<uint32_t>(flags));
#endif
    return effect;
}
#endif
GA2_END_DISC_NS

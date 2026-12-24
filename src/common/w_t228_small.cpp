// orig zettai 0x0012ecb0, mugen-1 0x0012f528, mugen-2 0x0012f370, eigou-1 0x0012f688, eigou-2 0x0012f528; cluster C00816
// Small common helpers: releasing finished voice entries, a quaternion to axis/angle, an event mask reader, a register
// copy, the destructor of twelve drawing children, a model list removal and a counter drawn on a sprite.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/fpu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx228(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // a virtual call through the table at object + tableAt: slot 1 (+8 adjust, +0xc entry) with a1 = 3, a2 = object
    void virtualDelete228(uint32_t object, uint32_t tableAt)
    {
        const uint32_t slot = load<uint32_t>(object + tableAt) + 8u;
        const uint32_t self = object + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(load<uint32_t>(slot + 4u), self, 3u, object);
    }
}

// Releases the voice entries (24 of them at +8 of the manager) whose record is finished: state word +8 not 0 and either
// not 5 or flag 0x100 set. The manager pointer is read again for every entry.
void Game_ReleaseFinishedVoices_C00816()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    for (uint32_t i = 0; i < 0x18u; ++i)
    {
        const uint32_t slot = load<uint32_t>(kData_Ptr_VoiceMgr_t228) + i * 4u + 8u;
        const uint32_t record = load<uint32_t>(slot);
        if (record == 0u || load<uint32_t>(record + 8u) == 0u)
            continue;
        if (load<uint32_t>(record + 8u) == 5u && (load<uint32_t>(record) & 0x100u) == 0u)
            continue;
        (void)Game_ReleaseVoiceEntry_C00807(gptr<void>(load<uint32_t>(kData_Ptr_VoiceMgr_t228)), gptr<void>(slot), 0u);
    }
}

// orig zettai 0x0012c338, mugen-1 0x0012cbb0, mugen-2 0x0012c9f8, eigou-1 0x0012cd10, eigou-2 0x0012cbb0; cluster C00765
// Quaternion (x y z w) to an axis and an angle; a tiny vector part gives the X axis and angle 0.
void Common_QuatToAxisAngle_C00765(gptr<float> quat, gptr<float> axis, gptr<float> angle)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t q = quat.addr, out = axis.addr, a = angle.addr;
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    store<uint32_t>(frame.addr() + 0x20u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    w114::save(frame, 0x18u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x28u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    const float x = load<float>(q);
    const float y = load<float>(q + 4u);
    const float z = load<float>(q + 8u);
    const float sum = (x * x + y * y) + z * z;
    const uint64_t wide = Libgcc_extendsfdf2(sum);
    if (Libgcc_cmpdf2(wide, load<uint64_t>(kData_Dbl_AxisEpsilon_t228)) <= 0)
    {
        store<uint32_t>(out + 8u, 0u);
        store<float>(out, 1.0f);
        store<uint32_t>(out + 4u, 0u);
        store<uint32_t>(a, 0u);
        return;
    }
    const float inverse = ::ga2::fdivS(1.0f, sqrtf(fabsf(sum)));
    store<float>(out, x * inverse);
    store<float>(out + 4u, load<float>(q + 4u) * inverse);
    store<float>(out + 8u, load<float>(q + 8u) * inverse);
    const float w = load<float>(q + 0xcu);
    if (w <= -1.0f || 1.0f <= w)
    {
        store<uint32_t>(a, 0u);
        return;
    }
    const float half = Libc_acosf_C05483(w);
    store<float>(a, half + half);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(MUGEN_1)
namespace
{
    constexpr uint32_t kFirst228 = 0x40u, kSecond228 = 0x80u;
}
#else
namespace
{
    constexpr uint32_t kFirst228 = 0x20u, kSecond228 = 0x40u;
}
#endif

// orig zettai 0x001536d8, mugen-1 0x001575f8, mugen-2 0x00153fc8; cluster C06769
// Takes the next pending event bit of self (+4) and clears it: with word +0 zero the first bit gives 0x27; the second
// gives 0x25 when word +0 is zero; otherwise -1.
int32_t Game_TakePendingEvent_C06769(gptr<void> self)
{
    const uint32_t mode = load<uint32_t>(self.addr);
    const uint32_t flags = load<uint32_t>(self.addr + 4u);
    if (mode == 0u && (flags & kFirst228) != 0u)
    {
        store<uint32_t>(self.addr + 4u, flags & ~kFirst228);
        return 0x27;
    }
    if ((flags & kSecond228) == 0u)
        return -1;
    store<uint32_t>(self.addr + 4u, flags & ~kSecond228);
    return mode == 0u ? 0x25 : -1;
}
#endif

// orig zettai 0x002608e8, mugen-1 0x0027c450, mugen-2 0x00262398, eigou-1 0x002891d0, eigou-2 0x0027d4c0; cluster C05535
// Copies one register value from one saved state to another: both addresses from get_reg_addr, the size from the byte
// table indexed by the register number; the copy is a tail call of memcpy.
gptr<void> Libgcc_CopyRegister_C05535(int32_t reg, gptr<void> from, gptr<void> to)
{
    uint32_t source, destination, size;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        source = get_reg_addr(reg, from);
        destination = get_reg_addr(reg, to);
        size = static_cast<uint32_t>(static_cast<int32_t>(
            load<int8_t>(kData_Table_RegisterSizes_t228 + static_cast<uint32_t>(reg))));
    }
    return Libc_memcpy(gptr<void>(destination), gptr<const void>(source), size);
}

// orig zettai 0x001f4fe0, mugen-1 0x0020e420, mugen-2 0x001f6a98, eigou-1 0x0021aa48, eigou-2 0x0020f180; cluster C03920
// Destructor of twelve pairs: deletes each child (+0x58 + 4 i) through its table at +8, destroys the animation
// (+0x88 + 4 i), and with flags bit 0 frees self (tail call).
void Game_DeleteTwelveAnimPairs_C03920(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x18u, w114::kS3);
        for (uint32_t i = 0; i < 12u; ++i)
        {
            const uint32_t child = load<uint32_t>(object + 0x58u + 4u * i);
            if (child != 0u)
                virtualDelete228(child, 8u);
            (void)AxlAnimDestroy(sx228(load<uint32_t>(object + 0x88u + 4u * i)));
        }
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kNumberAt228 = 0x12cu, kClumpList228 = 0x734u;
}
#else
namespace
{
    constexpr uint32_t kNumberAt228 = 0xf8u, kClumpList228 = 0x670u;
}
#endif

// orig mugen-1 0x00153230, eigou-1 0x00154d88, eigou-2 0x00153e48; cluster C01329
// Draws the number at self+0xf8 (+0x12c on eigou-1) over `sprite`, unless it is -1: digits from self+0x14 at the sprite's
// position, alpha its byte +0x13 over 255.
void Game_DrawCounterOnSprite_C01329(gptr<void> self, uint32_t unusedA1, uint32_t unusedA2, uint32_t unusedA3,
                                     gptr<void> sprite)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t number = load<uint32_t>(self.addr + kNumberAt228);
    if (number == 0xffffffffu)
        return;
    const uint32_t at = sprite.addr;
    const float alpha = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(load<uint8_t>(at + 0x13u))), 255.0f);
    const float y = load<float>(at + 0x18u);
    const float x = load<float>(at + 0x1cu);
    Game_DrawNumber_C01315(gptr<void>(self.addr + 0x14u), 1, static_cast<int64_t>(static_cast<int32_t>(number)), 1, 0, x, y,
                           15.0f, 1.0f, alpha);
}

// orig mugen-1 0x001d6e88, eigou-1 0x001de708, eigou-2 0x001d7a20; cluster C03119
// Releases the model of self+0x60: removes it from the list of the game's +4 object, deletes it, queues the handle at
// +0x104 when it is set and releases the clump parts of +0x64. eigou-1 also clears the unit's bit in the game mask.
void Game_ReleaseModelRecord_C03119(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t object = self.addr, block = object + 0x60u;
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_GameManager_t228) + 4u)),
                                       load<uint32_t>(block));
    const uint32_t model = load<uint32_t>(block);
    if (model != 0u)
        virtualDelete228(model, 0x1cu);
    if (load<uint32_t>(object + 0x104u) != load<uint32_t>(kData_Word_NullHandle_t228))
    {
        uint32_t pool = load<uint32_t>(kData_Ptr_RaHandlePool_t228);
        if (pool == 0u)
        {
            pool = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(pool));
            store<uint32_t>(kData_Ptr_RaHandlePool_t228, pool);
        }
        Common_QueueTreeOfHandle_C00102(sx228(pool), load<uint32_t>(block + 0xa4u));
        store<uint32_t>(block + 0xa4u, load<uint32_t>(kData_Word_NullHandle_t228));
    }
    Common_ReleaseClumpParts_C00646(gptr<void>(load<uint32_t>(kData_Ptr_GameObject_t228) + kClumpList228),
                                    gptr<void>(load<uint32_t>(block + 4u)));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t unit = load<uint32_t>(load<uint32_t>(block + 8u) + 0x170u);
    const uint32_t mask = ~(1u << (unit & 31u));
    const uint32_t game = load<uint32_t>(kData_Ptr_GameObject_t228);
    if (unit - 1u < 0xfu)
        store<uint32_t>(game + 0xb80u, load<uint32_t>(game + 0xb80u) & mask);
#endif
}
#endif
GA2_END_DISC_NS

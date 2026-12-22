// Wave t188, game: release and set-up routines of scenes and event objects. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x202a88, mugen-1 0x21c178, mugen-2 0x204530, eigou-1 0x228e30, eigou-2 0x21d1e8; cluster C04136
// Releases the thumbnail entries, then destroys the memory pool at +0xd4.
void Game_ReleaseThumbnailsAndPool_C04136(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    Game_ReleaseThumbnailEntries_C04141(self);
    Axl_FixedMemPoolDestroy(gptr<void>(self.addr + 0xd4u));
}

// orig zettai 0x155e08, mugen-1 0x159d78, mugen-2 0x156700, eigou-1 0x15bd40, eigou-2 0x15abe8; cluster C01421
// Constructor part of CScene_SlgNowLoading (the virtual table stored at +4): an empty list node, the state words, then a
// reference of the font texture, whose result is the result.
int32_t Game_InitSlgNowLoading_C01421(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t s = self.addr;
        at<uint32_t>(s + 4u) = kData_Vtbl_SlgNowLoading_t188;
        const uint32_t node = C00059(8u).addr;
        Common_ListInit(gptr<void>(node));
        at<uint32_t>(s + 8u) = node;
        at<uint32_t>(s + 0xcu) = 0u;
        at<uint32_t>(s + 0x24u) = 1u;
        at<uint32_t>(s + 0x10u) = 0u;
        at<uint32_t>(s + 0x14u) = 0u;
        at<uint32_t>(s + 0x18u) = 0u;
        at<uint32_t>(s + 0x1cu) = 0u;
        at<uint32_t>(s + 0x20u) = 0u;
    } // the frame is gone before the tail jump
    return Common_RefFontTextureTail_C00285();
}

// orig zettai 0x1ef5b0, mugen-1 0x208680, mugen-2 0x1f1068, eigou-1 0x214ca8, eigou-2 0x2093e0; cluster C03841
// Looks up the node of the handle at +0x2c (building the handle tables on first use) and latches its time: 1 when nothing
// was latched, else 0.
int32_t Game_AdvNodeNotLatched_C03841(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t global = kData_Ptr_RaHandleTables_t188;
    uint32_t tables = at<uint32_t>(global);
    if (tables == 0u)
    {
        tables = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(tables));
        at<uint32_t>(global) = tables;
    }
    const uint32_t node = HandleTable_GetValue(gptr<void>(tables), at<uint32_t>(self.addr + 0x2cu));
    return Game_LatchAdvNodeTime_C04220(gptr<void>(node)) == 0 ? 1 : 0;
}

// orig zettai 0x1d9330, mugen-1 0x1f19d0, mugen-2 0x1dadd8, eigou-1 0x1fbd08, eigou-2 0x1f25b0; cluster C03485
// Releases the finished slots, every effect of the pointer vector at +0x18c and the pool nodes of the 0x100 byte records of
// the vector at +0x19c, empties both vectors and clears slot 1 of the object at (global)+0xc.
void Game_ClearAdvEffects_C03485(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s = self.addr;
    const uint32_t effects = s + 0x18cu;
    Game_ReleaseFinishedSlots16_C03489(self);
    const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(at<uint32_t>(effects + 8u) - at<uint32_t>(effects + 4u)) >> 2);
    if (count != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t begin = at<uint32_t>(effects + 4u);
            const uint32_t cg = at<uint32_t>(s + 0x48u);
            (void)Game_ReleaseAdvEffect_C03501(gptr<void>(at<uint32_t>(begin + (i << 2))), gptr<void>(cg));
            ++i;
        } while (i < count);
    }
    const uint32_t begin = at<uint32_t>(effects + 4u);
    const uint32_t records = s + 0x19cu;
    const uint32_t end = at<uint32_t>(effects + 8u);
    (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
    const uint32_t finish = at<uint32_t>(effects + 8u);
    const uint32_t recordsEnd = at<uint32_t>(records + 8u);
    const uint32_t recordsBegin = at<uint32_t>(records + 4u);
    at<uint32_t>(effects + 8u) = finish - (end - begin);
    const uint32_t n = static_cast<uint32_t>(static_cast<int32_t>(recordsEnd - recordsBegin) >> 8);
    at<uint32_t>(sp) = begin;
    if (n != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t record = at<uint32_t>(records + 4u) + (i << 8);
            ++i;
            Game_ReleasePoolNodeAtAC_C03530(gptr<void>(record));
        } while (i < n);
    }
    const uint32_t first = at<uint32_t>(records + 4u);
    const uint32_t last = at<uint32_t>(records + 8u);
    at<uint32_t>(sp + 4u) = first;
    // The original steps a pointer from first to last by 0x100 with an empty body (the records have no destructor): it
    // only ends when the distance is a multiple of 0x100.
    while (((last - first) & 0xffu) != 0u)
        ::ga2::abi::spin();
    at<uint32_t>(records + 8u) = last - (last - first);
    const uint32_t root = at<uint32_t>(kData_Ptr_SceneRoot_t188);
    Common_ReplaceSlotObject_C00464(gptr<void>(at<uint32_t>(root + 0xcu)), 1, gptr<void>(0u));
}

// orig zettai 0x1e0d00, mugen-1 0x1f9368, mugen-2 0x1e27a8, eigou-1 0x203ad0, eigou-2 0x1f9f48; cluster C03605
// Releases the held resource cache, the three CG nodes at +0x58, the one at +0x64 and the texture at +0x68.
void Game_ReleaseSceneObjects_C03605(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCache = 0x6a8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCache = 0x680u;
#else
    constexpr uint32_t kCache = 0x67cu;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t s = self.addr;
    const uint32_t cache = at<uint32_t>(s + kCache);
    if (cache != 0u)
    {
        Game_ReleaseResCacheIfSelected_C03269(gptr<void>(cache), 3u);
        at<uint32_t>(s + kCache) = 0u;
    }
    for (uint32_t i = 0u; i < 3u; ++i)
    {
        const uint32_t node = at<uint32_t>(s + 0x58u + 4u * i);
        Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(s + 0x54u)), gptr<void>(node));
    }
    Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(s + 0x54u)), gptr<void>(at<uint32_t>(s + 0x64u)));
    const uint32_t texture = at<uint32_t>(s + 0x68u);
    if (texture != 0u)
    {
        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        at<uint32_t>(s + 0x68u) = 0u;
    }
}
GA2_END_DISC_NS

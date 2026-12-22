// t193: a scene object's release (C01317), the constructor of the snapshot menu task (C01479) and the material and
// motion setup of a background model (C03352). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t lw193g(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    void sw193g(uint32_t at, uint32_t value) { ::ga2::store<uint32_t>(at, value); }
    uint64_t sx193g(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The pairs of pool node words of C01317: outer count, the offsets of the two or three arrays ([count][2]) and the
    // number of single words from +0x14.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPairs = 5u, kFirst = 0x3cu, kSecond = 0x64u, kThird = 0u, kSingles = 0xau;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPairs = 8u, kFirst = 0x48u, kSecond = 0xc8u, kThird = 0x88u, kSingles = 0xdu;
#else
    constexpr uint32_t kPairs = 6u, kFirst = 0x44u, kSecond = 0xa4u, kThird = 0x74u, kSingles = 0xcu;
#endif

    void releaseWord(uint32_t at)
    {
        const uint32_t node = lw193g(at);
        if (node != 0u)
            Common_ReleasePoolNode_C00195(sx193g(node));
    }
}

// orig zettai 0x14e6b0, mugen-1 0x152170, mugen-2 0x14ef18, eigou-1 0x153a78, eigou-2 0x152d88; cluster C01317
// Releases the nodes of a scene object with an owner at +4: the Cg nodes at +0x10, +8 and +0xc, the pool nodes of the
// pair arrays (two on zettai and mugen-2, three elsewhere) and of the single words from +0x14, then the owner's node list
// (C00578 with flags 3, tail jump). Nothing without an owner. Frame 0x50: s0..s7 +0..+0x38, ra +0x40; eigou-1 0x40:
// s0..s6 +0..+0x30, ra +0x38.
void C01317(gptr<void> self)
{
    const uint32_t s = self.addr;
    uint32_t owner = 0u;
    {
#if GA2_DISC_IS(EIGOU_1)
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x28, w114::kS5);
        for (unsigned i = 0; i < 5u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x30, 22u);
        w114::save(frame, 0x38, w114::kRa);
#else
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x28, w114::kS5);
        for (unsigned i = 0; i < 5u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x30, 22u);
        w114::save(frame, 0x38, 23u);
        w114::save(frame, 0x40, w114::kRa);
#endif
        owner = lw193g(s + 4u);
        if (owner == 0u)
            return;
        const uint32_t node = lw193g(s + 0x10u);
        if (node != 0u)
        {
            sw193g(s + 0x10u, 0u);
            Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
        }
        for (uint32_t at = s + 8u; at != s + 0x10u; at += 4u)
        {
            const uint32_t child = lw193g(at);
            if (child != 0u)
                Common_ReleaseCgNode_C00549(gptr<void>(lw193g(s + 4u)), gptr<void>(child));
            sw193g(at, 0u);
        }
        for (uint32_t i = 0; i < kPairs; ++i)
            for (uint32_t j = 0; j < 2u; ++j)
            {
                const uint32_t at = s + 8u * i + 4u * j;
                releaseWord(at + kFirst);
                releaseWord(at + kSecond);
                if (kThird != 0u)
                    releaseWord(at + kThird);
                sw193g(at + kFirst, 0u);
                sw193g(at + kSecond, 0u);
                if (kThird != 0u)
                    sw193g(at + kThird, 0u);
            }
        for (uint32_t i = 0; i < kSingles; ++i)
        {
            releaseWord(s + 0x14u + 4u * i);
            sw193g(s + 0x14u + 4u * i, 0u);
        }
        owner = lw193g(s + 4u);
    }
    if (owner != 0u)
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        Common_DeleteCgNodeList_C00578(gptr<void>(owner), 3u);
        ::ga2::g_env.ctx->pc = pc;
    }
}

// orig zettai 0x1573b0, mugen-1 0x15d468, mugen-2 0x158e48, eigou-1 0x15f4c8, eigou-2 0x15de98; cluster C01479
// Constructor of the snapshot menu task: the task base (C00086, not at the front), the three vtables, the cleared words
// and three cleared blocks; mugen-1 and both eigou then run C01505 (tail jump). The original leaves the last callee's v0
// (memset's destination or C01505's leftovers). Frame 0x10: s0 +0, ra +8.
void C01479(gptr<void> self, uint32_t group)
{
    const uint32_t s = self.addr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kWords = 0xa8u, kBlock = 0x10cu, kBlockBytes = 0x28u, kTail = 0x134u, kTail2 = 0x13cu;
#else
    constexpr uint32_t kWords = 0x198u, kBlock = 0x364u, kBlockBytes = 0x50u, kTail = 0x3b4u, kTail2 = 0x3bcu;
#endif
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self, group, 0u);
        sw193g(s + 0x8u, kData_Vtbl_SnapMenu_t193);
        sw193g(s + 0x2cu, kData_Vtbl_SnapMenuSecond_t193);
        sw193g(s + 0x24u, kData_Vtbl_SnapMenuThird_t193);
        sw193g(s + 0x48u, 0u);
        sw193g(s + 0x4cu, 0u);
        sw193g(s + 0x50u, 0u);
        sw193g(s + kWords, 0u);
        sw193g(s + kWords + 0x8u, 0u);
        sw193g(s + kWords + 0xcu, 0u);
        sw193g(s + kWords + 0x10u, 0u);
        (void)Libc_memset(gptr<void>(s + kBlock), 0, kBlockBytes);
        (void)Libc_memset(gptr<void>(s + kTail), 0, 8u);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        (void)Libc_memset(gptr<void>(s + kTail2), 0, 0x14u);
#endif
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)Libc_memset(gptr<void>(s + kTail2), 0, 0x14u);
#else
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    ShortC1_C01505(self);
    ::ga2::g_env.ctx->pc = pc;
#endif
}

// orig zettai 0x1d3908, mugen-1 0x1ebb38, mugen-2 0x1d53a8, eigou-1 0x1f5b28, eigou-2 0x1ec718; cluster C03352
// Looks up the record +0x54 of the 0xa0-byte material table (index checked against the count; a bad one reads address
// 0x98); when the record's flag word has bit 0, the named texture material of the clump (+0x58 -> +4) goes to +0x6c and
// its index to +0x70, else +0x6c is cleared (+0x70 stays -1). Then, when C03361 says so, gives the animation +0x60 the
// motion data +0x5c, sets its float +4 to 0 and word +0 to 3, and updates it by 0. Frame 0x20: s0 +0, ra +8, f20 +0x10.
void C03352(gptr<void> self)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    const int32_t index = static_cast<int32_t>(lw193g(s + 0x54u));
    const bool valid = index >= 0 && static_cast<uint32_t>(index) < lw193g(kData_Word_MaterialCount_t193);
    uint32_t record = 0u;
    if (valid)
        record = lw193g(kData_Ptr_MaterialTable_t193) + static_cast<uint32_t>(index) * 0xa0u;
    sw193g(s + 0x70u, 0xffffffffu);
    if ((lw193g(record + 0x98u) & 1u) != 0u)
    {
        const uint32_t clump = lw193g(lw193g(s + 0x58u) + 4u);
        const gptr<void> material = Game_FindNamedTextureMaterial_C03350(sx193g(clump), gptr<uint32_t>(s + 0x70u));
        sw193g(s + 0x6cu, material.addr);
    }
    else
        sw193g(s + 0x6cu, 0u);
    if (Game_IsWord5CNonZero(self) == 0u)
        return;
    const uint32_t data = lw193g(s + 0x5cu);
    AxlAnimSetMotionData(gptr<void>(lw193g(s + 0x60u)), gptr<void>(data));
    Axl_SetFloat_4(gptr<void>(lw193g(s + 0x60u)), 0.0f);
    Axl_SetWord_0(gptr<void>(lw193g(s + 0x60u)), 3u);
    AxlAnimUpdate(gptr<void>(lw193g(s + 0x60u)), 0.0f);
}
GA2_END_DISC_NS

// Small routines of the game proper (wave t59): the pool node release of an entry table (C01187, eigou-1), the element reset of the
// LOD model list (C02343), the CG list hiding of a scene object (C02200), the limited step of a float (C03077), the destructor of an
// entry vector object (C04082) and the crossing test with the grid resolver tail call (C01770). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t59.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // lw into a 64-bit register: the sign-extended word
    [[maybe_unused]] inline uint64_t sext(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014ac58; cluster C01187
// self holds an entry count at +0x28 and a pointer at +0x34 to entries of 0x150 bytes. Every entry whose word +0x14c is non-zero
// gives that node back to the node pool (Common_ReleasePoolNode_C00195; the count is read again after each release) and clears the
// word. The table pointer is read afresh for every entry.
void Game_ReleaseEntryPoolNodes_C01187(gptr<void> self)
{
    int32_t count = field<int32_t>(self, 0x28);
    int32_t i = 0;
    if (count <= 0)
        return;
    uint32_t offset = 0u;
    do
    {
        const gptr<void> entry(field<uint32_t>(self, 0x34) + offset);
        offset += 0x150u;
        const uint32_t node = field<uint32_t>(entry, 0x14C);
        if (node != 0u)
        {
            Common_ReleasePoolNode_C00195(sext(node));
            count = field<int32_t>(self, 0x28);
            field<uint32_t>(entry, 0x14C) = 0u;
        }
        i = i + 1;
    } while (i < count);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0019d908, eigou-1 0x001a2da8, eigou-2 0x0019e490; cluster C02343
// The reset of one element of the model list (the loop body of Game_ResetLodModelList_C02330): +0x98 = 1, +0x94 = 0, +0x8c = +0x90,
// +0xc0 = +0x9c = +0xbc = +0xe4 = 0, +0xac = 1, the matrix at +0x40 is the identity (rows built in vf4..vf7), and when
// Game_GetCountOfList40 of self + 4 is positive CLODModel_vfn_5(self + 4, 0) is called. (v0 is a callee's result and is not returned.)
void Game_ResetLodModelElement_C02343(gptr<void> self)
{
    namespace vu0 = ::ga2::vu0;
    field<uint32_t>(self, 0x98) = 1u;
    const uint32_t word = field<uint32_t>(self, 0x90);
    field<uint32_t>(self, 0x94) = 0u;
    field<uint32_t>(self, 0x8C) = word;
    field<uint32_t>(self, 0xC0) = 0u;
    field<uint32_t>(self, 0x9C) = 0u;
    field<uint32_t>(self, 0xAC) = 1u;
    field<uint32_t>(self, 0xBC) = 0u;
    field<uint32_t>(self, 0xE4) = 0u;
    const vu0::Vec vf0 = vu0::reg(0);
    vu0::Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const vu0::Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
    const vu0::Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
    const vu0::Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    const uint32_t matrix = self.addr + 0x40u;
    vu0::sqc2(matrix + 0x30u, vf4);
    vu0::sqc2(matrix + 0x20u, vf5);
    vu0::sqc2(matrix + 0x10u, vf6);
    vu0::sqc2(matrix, vf7);
    const gptr<void> list(self.addr + 4u);
    if (Game_GetCountOfList40(list) > 0)
        CLODModel_vfn_5(list, 0);
}

// orig mugen-1 0x0018eb48, eigou-1 0x001941a8, eigou-2 0x0018f6a8; cluster C02200
// Hides ten CG lists of the scene object (Game_SetCgListVisible(list, 0) at +0x86c, +0x8fc, +0x920, +0x944, +0x968, +0x9d4, +0x9f8,
// +0x9b0, +0x98c, +0xa24; each +0x108 on eigou-1: +0x974 ...) and, when the global word kData_Flag_C02200 is non-zero (read after the ten),
// the three lists at +0x890, +0x8b4 and +0x8d8 (+0x108 on eigou-1) as well.
void Game_HideCgListsOfObject_C02200(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst[] = {0x974u, 0xA04u, 0xA28u, 0xA4Cu, 0xA70u, 0xADCu, 0xB00u, 0xAB8u, 0xA94u, 0xB2Cu};
    constexpr uint32_t kExtra[] = {0x998u, 0x9BCu, 0x9E0u};
#else
    constexpr uint32_t kFirst[] = {0x86Cu, 0x8FCu, 0x920u, 0x944u, 0x968u, 0x9D4u, 0x9F8u, 0x9B0u, 0x98Cu, 0xA24u};
    constexpr uint32_t kExtra[] = {0x890u, 0x8B4u, 0x8D8u};
#endif
    for (const uint32_t offset : kFirst)
        Game_SetCgListVisible(gptr<void>(self.addr + offset), 0);
    if (at<uint32_t>(kData_Flag_C02200) != 0u)
        for (const uint32_t offset : kExtra)
            Game_SetCgListVisible(gptr<void>(self.addr + offset), 0);
}

// orig mugen-1 0x001d0780, eigou-1 0x001d7ec8, eigou-2 0x001d1318; cluster C03077
// f12 = delta, f13 = position, self a record whose word +0x58 selects a parameter block (nonzero: floats +0xd4 rate, +0xd8 / +0xdc
// position limits, +0xcc / +0xd0 value limits; zero: +0xa4, +0xa8 / +0xac, +0x9c / +0xa0) of the object at +0x30. The step is
// rate * delta when position <= the first limit, (-rate) * delta when the second limit <= position, else 0.0 * delta. The step is
// added to the float at +0x20, which is then lowered to the upper value limit when that is <= it and raised to the lower limit when
// it is <= that limit (the stored float is read back for the second test).
void Game_StepFloat20WithLimits_C03077(float delta, float position, gptr<void> self)
{
    const gptr<void> params(field<uint32_t>(self, 0x30));
    uint32_t kRate, kLow, kHigh, kUpper, kLower;
    if (field<int32_t>(self, 0x58) != 0)
    {
        kRate = 0xD4u; kLow = 0xD8u; kHigh = 0xDCu; kUpper = 0xCCu; kLower = 0xD0u;
    }
    else
    {
        kRate = 0xA4u; kLow = 0xA8u; kHigh = 0xACu; kUpper = 0x9Cu; kLower = 0xA0u;
    }
    float step = 0.0f;
    if (position <= field<float>(params, kLow))
        step = field<float>(params, kRate);
    else if (field<float>(params, kHigh) <= position)
        step = -field<float>(params, kRate);
    step = step * delta;
    const float sum = field<float>(self, 0x20) + step;
    field<float>(self, 0x20) = sum;
    const float upper = field<float>(params, kUpper);
    if (upper <= sum)
        field<float>(self, 0x20) = upper;
    const float lower = field<float>(params, kLower);
    if (field<float>(self, 0x20) <= lower)
        field<float>(self, 0x20) = lower;
}
#endif

// orig zettai 0x001ff300, mugen-1 0x002189a0, mugen-2 0x00200da8, eigou-1 0x002255a0, eigou-2 0x00219a10; cluster C04082
// Destructor of an object holding a vector of 8 byte entries at [+4, +8) (the second word of an entry is a node): every non-zero
// entry node is released with C00060 (the end word is read again after each release), then the vector buffer at +4 is returned to
// the default heap (C00024, source file string kData_File_C04082, line 0x86) when it is not 0, and with bit 0 of flags the object
// itself is deleted (C00060). Returns the result of that deletion, else 0 (the original's v0 is the andi of the flag test).
uint64_t Game_DestroyEntryVector_C04082(gptr<void> self, uint32_t flags)
{
    uint32_t cursor = field<uint32_t>(self, 4);
    uint32_t end = field<uint32_t>(self, 8);
    if (cursor != end)
    {
        do
        {
            const uint32_t node = field<uint32_t>(gptr<void>(cursor), 4);
            cursor += 8u;
            if (node != 0u)
            {
                (void)C00060(gptr<void>(node));
                end = field<uint32_t>(self, 8);
            }
        } while (cursor != end);
    }
    const uint32_t buffer = field<uint32_t>(self, 4);
    if (buffer != 0u)
        (void)C00024(gptr<void>(kData_Heap_C04082), gptr<void>(buffer), kData_File_C04082, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001670f8, mugen-1 0x00171a90, mugen-2 0x00168b98, eigou-1 0x00175760, eigou-2 0x001725b0; cluster C01770
// The x and z floats (+0 and +8) of both points scaled by 0.001 (0x3a83126e) go to Game_FindCrossingMapSegment(.., self, 0). With no
// crossing the three floats of pointB are copied to out and 1 is returned; otherwise the function tail-jumps to
// Game_ResolveGridTransition_C01767(self, out, pointA, pointB) and returns its result. The tail jump leaves the machine context as
// a jump with the stack restored (see Game_CallResolveGridTransition_C01700).
uint32_t Game_ResolveTransitionIfNoCrossing_C01770(gptr<void> self, gptr<float> out, gptr<float> pointA, gptr<float> pointB)
{
    constexpr uint32_t entry = kAddr_Game_ResolveTransitionIfNoCrossing_C01770;
    constexpr uint32_t kJumpOffset = 0xBCu; // the J of the tail call, the same on every disc
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const float scale = floatFromBits(0x3A83126Eu);
    float ax = field<float>(pointA, 0);
    float ay = field<float>(pointA, 8);
    float bx = field<float>(pointB, 0);
    float by = field<float>(pointB, 8);
    ax = ax * scale;
    ay = ay * scale;
    bx = bx * scale;
    by = by * scale;
    if (Game_FindCrossingMapSegment(ax, ay, bx, by, self, gptr<float>(0u)) == 0)
    {
        field<uint32_t>(out, 0) = field<uint32_t>(pointB, 0);
        field<uint32_t>(out, 4) = field<uint32_t>(pointB, 4);
        field<uint32_t>(out, 8) = field<uint32_t>(pointB, 8);
        return 1u;
    }
    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + kJumpOffset;
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Game_ResolveGridTransition_C01767;
    }
    return Game_ResolveGridTransition_C01767(self, out, pointA, pointB);
}
GA2_END_DISC_NS

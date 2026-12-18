// Wave t95, game: the two consumers of C02336 that pick the pointer-vector nodes (C02344 from the front, C02345 from the back) and the
// integration step of the particle object (C06357, vtable slot 3 of CSlgParticleObj, RTTI name from db/vtables.tsv). Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

}

// orig zettai 0x00190338, mugen-1 0x0019d9d0, mugen-2 0x00191dd8, eigou-1 0x001a2e70, eigou-2 0x0019e558; cluster C02344
// descriptive name: walks the pointer vector [context + 8, context + 0xc) from the front and takes the first node whose signed word
// +0x8c is positive. It is stored in the request (kChosen), then Game_ConsumeNodeAmount_C02336(context, amount = request word +0x20,
// node, extra = request word +0x24) runs. With no such node nothing happens. context goes to the callee as the whole register (the
// vector is read through its low word); the node, amount and extra are sign-extended words.
void Game_ConsumeFirstPositiveNode_C02344(uint64_t context, gptr<void> request)
{
    // The request word the chosen node is recorded in (sw to a1 + offset), per disc from the listing.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kChosen = 0x40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChosen = 0x44u;
#else
    constexpr uint32_t kChosen = 0x3Cu; // zettai, mugen-2
#endif
    const gptr<void> self(static_cast<uint32_t>(context));
    uint32_t cursor = field<uint32_t>(self, 8);
    const uint32_t end = field<uint32_t>(self, 0xC);
    uint32_t node;
    for (;;)
    {
        if (cursor == end)
            return;
        node = field<uint32_t>(gptr<void>(cursor), 0);
        if (field<int32_t>(gptr<void>(node), 0x8C) > 0)
            break;
        cursor += 4u;
    }
    field<uint32_t>(request, kChosen) = node;
    const uint32_t extra = field<uint32_t>(request, 0x24);
    const uint32_t amount = field<uint32_t>(request, 0x20);
    Game_ConsumeNodeAmount_C02336(context, static_cast<int64_t>(static_cast<int32_t>(amount)), widen(node), widen(extra));
}

// orig zettai 0x00190390, mugen-1 0x0019da28, mugen-2 0x00191e30, eigou-1 0x001a2ec8, eigou-2 0x0019e5b0; cluster C02345
// descriptive name: when the flag word of the game object (the word behind the global pointer kData_GamePtr_2cca6c, +0x5f0; +0x6a0 on
// mugen-1 and eigou-2, +0x764 on eigou-1) is not 0, walks the pointer vector [context + 8, context + 0xc) from the back, starting with
// the last element without a test for an empty vector (the original enters the loop at the step). A node whose signed word +0x8c is
// positive gets Game_ConsumeNodeAmount_C02336(context, min(count, remaining), node, extra = request word +0x24); the remaining amount
// (request word +0x20, a signed 32 bit value) then drops by the node's count read again. When it is no longer positive the node is
// stored in the request (kChosen) and the walk ends; the walk also ends when the cursor reaches the vector's start (read again for every
// step).
void Game_ConsumeNodesFromBack_C02345(uint64_t context, gptr<void> request)
{
    // The request word the chosen node is recorded in (sw to a1 + offset), per disc from the listing.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kChosen = 0x40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChosen = 0x44u;
#else
    constexpr uint32_t kChosen = 0x3Cu; // zettai, mugen-2
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x764u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlag = 0x6A0u;
#else
    constexpr uint32_t kFlag = 0x5F0u;
#endif
    uint32_t remaining = field<uint32_t>(request, 0x20);
    if (field<uint32_t>(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), kFlag) == 0u)
        return;
    const gptr<void> self(static_cast<uint32_t>(context));
    uint32_t cursor = field<uint32_t>(self, 0xC);
    for (;;)
    {
        cursor -= 4u;
        const int32_t count = field<int32_t>(gptr<void>(field<uint32_t>(gptr<void>(cursor), 0)), 0x8C);
        if (count > 0)
        {
            const int32_t limit = static_cast<int32_t>(remaining);
            const int32_t amount = count < limit ? count : limit;
            Game_ConsumeNodeAmount_C02336(context, amount, widen(field<uint32_t>(gptr<void>(cursor), 0)),
                                          widen(field<uint32_t>(request, 0x24)));
            const uint32_t node = field<uint32_t>(gptr<void>(cursor), 0);
            remaining -= field<uint32_t>(gptr<void>(node), 0x8C);
            if (!(static_cast<int32_t>(remaining) > 0))
            {
                field<uint32_t>(request, kChosen) = node;
                return;
            }
        }
        if (cursor == field<uint32_t>(self, 8))
            return;
    }
}

// orig zettai 0x0028a020, mugen-1 0x002a62c8, mugen-2 0x0028bb30, eigou-1 0x002b4068, eigou-2 0x002a7348; cluster C06357
// CSlgParticleObj::vfn_3 (vtable slot 3 of 15CSlgParticleObj, db/vtables.tsv): an integration step of dt (f12). In VU0 macro mode the
// vector at +0x20 times dt (x, y, z only; vmulx by the float's bits) is added to the vector at +0x10 (w kept), that vector times dt is
// added to the vector at +0 (w kept) and the float at +0x40 grows by dt. The original goes through its own stack slot for each product;
// the products are taken directly. Leaves vf4 = the last sum and vf5 = the last product (the reload of the stack slot). The quadword
// accesses ignore the low four address bits, the float at +0x40 does not.
// UNVERIFIED: t9 (mfc1 target) and f0 (the new float at +0x40) are not set in the context.
void CSlgParticleObj_vfn_3(gptr<void> self, float dt)
{
    namespace vu0 = ::ga2::vu0;
    const uint32_t base = self.addr;
    vu0::Vec vf4 = vu0::lqc2(base + 0x20u);
    vu0::Vec vf5 = vu0::qmtc2AfterMfc1(dt, 25); // mfc1 $t9, $f12; qmtc2.ni $t9, $vf5
    vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
    vu0::Vec product = vf4; // sqc2 to the stack, reloaded below
    vf4 = vu0::lqc2(base + 0x10u);
    vf5 = product;
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    vu0::sqc2(base + 0x10u, vf4);
    vf4 = vu0::lqc2(base + 0x10u);
    vf5 = vu0::qmtc2AfterMfc1(dt, 25);
    vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
    product = vf4;
    vf4 = vu0::lqc2(base);
    vf5 = product;
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    vu0::sqc2(base, vf4);
    field<float>(self, 0x40) = field<float>(self, 0x40) + dt;
    vu0::set(4, vf4);
    vu0::set(5, vf5);
}
GA2_END_DISC_NS

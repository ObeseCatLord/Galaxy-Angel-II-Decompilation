// t144, game: three functions of the model-collection resource cache (gap file slg_sys_modelcol_to_rescache_*): the per-frame update
// of the node list (C02987), the fade-node update that finishes with an unlink (C02989), the initialiser C03228 and the destructor of a LOD model holder
// (C06947). Names are descriptive; every number that differs between the discs comes from that disc's listing.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // Unlinks `node` from the chain (+0x70 previous, +0x74 next, head word of the list at +0xC) and pushes it on the list's free
    // word (+8): the tail of C02989, the same sequence as the fade-node updates of t135.
    void unlinkAndRecycle144(uint32_t list, uint32_t node)
    {
        const uint32_t next = at<uint32_t>(node + 0x74u);
        if (next != 0u)
        {
            const uint32_t previous = at<uint32_t>(node + 0x70u);
            if (previous == 0u)
            {
                at<uint32_t>(list + 0xCu) = next;
                at<uint32_t>(next + 0x70u) = 0u;
            }
            else
            {
                at<uint32_t>(next + 0x70u) = previous;
                const uint32_t previousAgain = at<uint32_t>(node + 0x70u);
                const uint32_t nextAgain = at<uint32_t>(node + 0x74u);
                at<uint32_t>(previousAgain + 0x74u) = nextAgain;
            }
        }
        else
        {
            const uint32_t previous = at<uint32_t>(node + 0x70u);
            if (previous == 0u)
                at<uint32_t>(list + 0xCu) = 0u;
            else
                at<uint32_t>(previous + 0x74u) = 0u;
        }
        at<uint32_t>(node + 0x74u) = at<uint32_t>(list + 8u);
        at<uint32_t>(list + 8u) = node;
    }
}

// orig zettai 0x001c0af8, mugen-1 0x001c5120, mugen-2 0x001c2598, eigou-1 0x001cc6c0, eigou-2 0x001c5cb8; cluster C02987
// Descriptive name: `self` (a0) holds the node list at +0x60 (word +4 an object whose words +0 and +4 are two callbacks, word +0xC the
// first node, the nodes chained by word +0x74, the floats +0x10 / +0x14, and the word +0x18, which is the state word self + 0x78).
// dt (f12) is kept in f20. The first callback (word +0 of the object at list +4) runs with (self, dt); unless the state is 2 the
// second (word +4) runs for each node in chain order with (self, node, dt) (the next link is read before the call), then both
// floats +0x10 / +0x14 of the list grow by dt and the state becomes 1. Frame 0x30: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20.
void Game_UpdateNodeList_C02987(gptr<void> self, float dt)
{
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x20u, std::bit_cast<uint32_t>(ctx->f[20]));
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt; // mov.s f20, f12 in the delay slot of the first jalr
    const uint32_t list = self.addr + 0x60u; // s1
    {
        const uint32_t object = field<uint32_t>(gptr<void>(list), 4u);
        const uint32_t callback = field<uint32_t>(gptr<void>(object), 0u);
        ::ga2::call<void(gptr<void>, float)>(callback, self, dt);
    }
    if (field<uint32_t>(self, 0x78u) != 2u)
    {
        uint32_t node = field<uint32_t>(gptr<void>(list), 0xCu); // s0
        while (node != 0u)
        {
            const uint32_t object = field<uint32_t>(gptr<void>(list), 4u);
            const uint32_t next = field<uint32_t>(gptr<void>(node), 0x74u);
            const uint32_t callback = field<uint32_t>(gptr<void>(object), 4u);
            ::ga2::call<void(gptr<void>, gptr<void>, float)>(callback, self, gptr<void>(node), ctx->f[20]);
            node = next;
        }
        float f0 = field<float>(gptr<void>(list), 0x10u);
        float f1 = field<float>(gptr<void>(list), 0x14u);
        f0 = f0 + ctx->f[20];
        field<uint32_t>(gptr<void>(list), 0x18u) = 1u;
        f1 = f1 + ctx->f[20];
        field<float>(gptr<void>(list), 0x10u) = f0;
        field<float>(gptr<void>(list), 0x14u) = f1;
    }
    ctx->f[20] = savedF20;
}

// orig zettai 0x001c0bd8, mugen-1 0x001c5200, mugen-2 0x001c2678, eigou-1 0x001cc7a0, eigou-2 0x001c5d98; cluster C02989
// Descriptive name (sibling of C02971 / C02974 of the model-collection resource cache): `manager` (a0) holds the lists at +0x60,
// `node` (a1) the fade time +0x40 and the update object vtable at +0x78. The update entry (vtable +0x18: adjust halfword, function at
// +0x1C) is called with the adjusted node only; the words +0x44 and +0x48 become 1.0 - time / 0.3 (0x3E999999); from time 0.3 on the
// node leaves its chain and is pushed on the manager's free list (+0x68). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_UpdateTimedFadeNode_C02989(gptr<void> manager, gptr<void> node)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    {
        const uint32_t entry = field<uint32_t>(node, 0x78u) + 0x18u;
        const int16_t adjust = at<int16_t>(entry);
        const uint32_t function = at<uint32_t>(entry + 4u);
        ::ga2::call<void(gptr<void>)>(function, gptr<void>(node.addr + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    }
    const float limit = std::bit_cast<float>(0x3E999999u); // 0.3
    const float one = std::bit_cast<float>(0x3F800000u);
    const float time = field<float>(node, 0x40u);
    const float quotient = time / limit;
    const bool done = limit <= time; // c.le.s
    const float fade = one - quotient;
    field<float>(node, 0x48u) = fade;
    field<float>(node, 0x44u) = fade;
    if (done)
        unlinkAndRecycle144(manager.addr + 0x60u, node.addr);
}

// orig zettai 0x001cbe28, mugen-1 0x001e3930, mugen-2 0x001cd8c8, eigou-1 0x001ed870, eigou-2 0x001e4510; cluster C03228
// Descriptive name (gap file slg_sys_modelcol_to_rescache_21; the cluster's bytes after the first return belong to other entry points):
// initialises the fixed 30 byte string at the start of the object (Common_FixString30_Init(self): a0 is passed unchanged, the +0x28 is
// added to s0 in the delay slot) and clears the three words at +0x2c, +0x30 and +0x34 (the sub-object at +0x28 is a vector: +4 begin,
// +8 end, +0xC capacity). Frame 0x20: s0 +0x10, ra +0x18.
void Game_InitFixStringAndVector_C03228(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kRa);
    Common_FixString30_Init(self);
    const uint32_t vector = self.addr + 0x28u; // s0
    at<uint32_t>(vector + 0xCu) = 0u;
    at<uint32_t>(vector + 4u) = 0u;
    at<uint32_t>(vector + 8u) = 0u;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00190280, mugen-2 0x00191d20; cluster C06947 (only these two discs have it)
// Descriptive name: destructor-shaped function of the owner of a CLODModel at +4 (gap file slg_sys_modelcol_to_rescache_08):
// CLODModel::vfn_3(self + 4), C01795(self + 0xA4, 2), CLODModel::vfn_1(self + 4, 2); when bit 0 of the flags (a1) is set the heap
// release C00060(self) is a tail call (sp is restored first) and its result is returned, otherwise v0 is CLODModel::vfn_1's.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t Game_DestroyLodModelHolder_C06947(gptr<void> self, uint32_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        const gptr<void> model(self.addr + 4u);
        CLODModel_vfn_3(model);
        const uint32_t releaseFlag = flags & 1u;
        C01795(gptr<void>(self.addr + 0xA4u), 2u);
        result = CLODModel_vfn_1(model, 2u);
        if (releaseFlag == 0u)
            return result;
    }
    return C00060(self);
}
#endif
GA2_END_DISC_NS
